#include <exception>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include <windows.h>
#include <knownfolders.h>

#include "Version.h"
#include "core/log/Log.h"
#include "core/download/CoverArt.h"
#include "core/download/Downloader.h"
#include "core/library/Library.h"
#include "core/matching/CandidateSearch.h"
#include "core/matching/YouTubeMusicSearch.h"
#include "core/playlists/PlaylistLookup.h"
#include "core/settings/Settings.h"
#include "core/settings/SettingsStore.h"
#include "core/sources/SpotifyUrls.h"
#include "core/state/StateStore.h"
#include "core/sync/SyncEngine.h"
#include "core/sync/TrackDownload.h"
#include "core/tools/Ffmpeg.h"
#include "core/tools/ToolFolder.h"
#include "core/tools/ToolManager.h"
#include "core/tools/ToolRunner.h"
#include "core/tools/YtDlp.h"
#include "platform/win32/BCryptHasher.h"
#include "platform/win32/ComApartment.h"
#include "platform/win32/Environment.h"
#include "platform/win32/KnownFolder.h"
#include "platform/win32/MinizArchiveExtractor.h"
#include "platform/win32/Utf16.h"
#include "platform/win32/Win32FileOps.h"
#include "platform/win32/Win32ProcessRunner.h"
#include "platform/win32/Win32TextNormalizer.h"
#include "platform/win32/Win32TimeZone.h"
#include "platform/win32/WinHttpClient.h"
#include "ui/FatalError.h"
#include "ui/events/CoreEventQueue.h"
#include "ui/framework/AcceleratorTable.h"
#include "ui/framework/CommonControls.h"
#include "ui/framework/GdiPlusSession.h"
#include "ui/framework/MessageLoop.h"
#include "ui/main/MainAccelerators.h"
#include "ui/main/MainWindow.h"

namespace {

// The UI checks point the app at a folder, a GitHub, a Spotify and a YouTube Music of their own, so they never touch the
// user's files or the network
std::filesystem::path data_folder() {
    if (std::optional<std::wstring> folder = westie::platform::win32::environment_variable(L"WESTIELIB_DATA_DIR"); folder && !folder->empty()) {
        return *folder;
    }
    return westie::platform::win32::known_folder(FOLDERID_LocalAppData) / L"WestieLib";
}

std::string service_url(const wchar_t* variable, std::string_view url) {
    if (std::optional<std::wstring> replaced = westie::platform::win32::environment_variable(variable); replaced && !replaced->empty()) {
        return westie::platform::win32::to_utf8(*replaced);
    }
    return std::string(url);
}

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int show_command) {
    try {
        westie::platform::win32::ComApartment com;
        westie::platform::win32::Win32FileOps files;
        westie::platform::win32::WinHttpClient http(L"WestieLib/" WESTIELIB_VERSION_STRING);
        westie::platform::win32::BCryptHasher hasher;
        westie::platform::win32::MinizArchiveExtractor archives;
        westie::platform::win32::Win32ProcessRunner processes;
        westie::platform::win32::Win32TextNormalizer normalizer;
        std::filesystem::path data = data_folder();
        westie::core::SettingsStore settings_store(
                files, data / L"settings.json", {.library_path = westie::platform::win32::known_folder(FOLDERID_Music) / L"WestieLib"}
        );
        // A settings file that doesn't read stops the app before it shows anything
        westie::core::Settings settings = settings_store.load();
        // So does a state file that doesn't read
        westie::core::StateStore state(files, data / L"state.json");

        // The window goes before the tool manager, the look-up and the sync, whose workers may still report into the queue
        // while they stop
        westie::ui::CoreEventQueue events;
        // So is the log, which they write to
        westie::platform::win32::Win32TimeZone time_zone;
        westie::core::Log log(files, data / L"logs", time_zone, events);
        westie::core::Library library(state, files, settings_store, log);
        // The queue holds what it finds until the window takes events
        library.forget_missing_files(events);
        westie::core::ToolFolder tool_folder(data / L"tools");
        westie::core::ToolManager tools(
                {.files = files, .http = http, .hasher = hasher, .archives = archives}, service_url(L"WESTIELIB_GITHUB_API", "https://api.github.com"),
                tool_folder, events, log
        );
        westie::core::ToolRunner tool_runner(tool_folder, files, processes, log);
        westie::core::YtDlp yt_dlp(tool_runner);
        westie::core::SpotifyUrls spotify{
            .web = service_url(L"WESTIELIB_SPOTIFY_URL", "https://open.spotify.com"),
            .api = service_url(L"WESTIELIB_SPOTIFY_API", "https://api-partner.spotify.com"),
        };
        westie::core::PlaylistLookup lookup(yt_dlp, http, spotify.web, events, log);
        // One for the sync and the Choose match dialog, which share the connection it calibrates its timeout on
        westie::core::YouTubeMusicSearch youtube_music(http, service_url(L"WESTIELIB_YTMUSIC_API", "https://music.youtube.com"));
        westie::core::Ffmpeg ffmpeg(tool_runner);
        westie::core::Downloader downloader(yt_dlp, tool_folder, files);
        westie::core::CoverArt cover_art(http, ffmpeg, files);
        westie::core::TrackDownload track_download(downloader, cover_art, files, log);
        westie::core::SyncEngine sync(
                yt_dlp, tool_folder, http, normalizer, spotify, youtube_music, library, events, log,
                {.download = track_download, .files = files, .settings = settings_store, .work_folder = data / L"work"}
        );
        westie::core::CandidateSearch candidate_search(youtube_music, normalizer, state, events, log);

        westie::ui::framework::init_common_controls();
        westie::ui::framework::GdiPlusSession gdi_plus;
        westie::ui::MainWindow window(settings_store, settings, library, events, tools, lookup, sync, candidate_search, normalizer, log);
        westie::ui::framework::AcceleratorTable accelerators = westie::ui::build_main_accelerators();
        // Started before the window shows, so its first paint already knows of the run
        tools.run(settings.auto_update_tools);
        window.show(show_command);
        return westie::ui::framework::MessageLoop{}.run(window.hwnd(), accelerators);
    } catch (const std::exception& error) {
        westie::ui::show_fatal_error(error.what());
    } catch (...) {
        westie::ui::show_fatal_error("Unknown error.");
    }

    return 1;
}
