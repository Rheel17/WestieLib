#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include <windows.h>

#include "core/library/FilesMissing.h"
#include "core/library/Library.h"
#include "core/log/Log.h"
#include "core/log/LogLine.h"
#include "core/log/LogSubject.h"
#include "core/matching/CandidateSearch.h"
#include "core/matching/CandidateSearchResults.h"
#include "core/playlists/PlaylistLink.h"
#include "core/playlists/PlaylistLookedUp.h"
#include "core/playlists/PlaylistLookup.h"
#include "core/settings/Settings.h"
#include "core/settings/SettingsStore.h"
#include "core/state/State.h"
#include "core/sync/PlaylistFetchFailed.h"
#include "core/sync/PlaylistFetched.h"
#include "core/sync/PlaylistFetching.h"
#include "core/sync/PlaylistPageFetched.h"
#include "core/sync/SyncEngine.h"
#include "core/sync/SyncFinished.h"
#include "core/sync/SyncQueued.h"
#include "core/sync/TrackMatching.h"
#include "core/sync/TrackStatusChanged.h"
#include "core/sync/TracksMerged.h"
#include "core/sync/TracksQueued.h"
#include "core/tools/ToolManager.h"
#include "core/tools/ToolStatus.h"
#include "core/tools/ToolsChecked.h"
#include "core/tools/ToolsRunChanged.h"
#include "platform/TextNormalizer.h"
#include "ui/TrackCounts.h"
#include "ui/commands/CommandId.h"
#include "ui/commands/CommandState.h"
#include "ui/dialogs/AddPlaylistDialog.h"
#include "ui/dialogs/ChooseMatchDialog.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/events/CoreEventQueue.h"
#include "ui/framework/Dpi.h"
#include "ui/framework/FocusMemory.h"
#include "ui/framework/FontSet.h"
#include "ui/framework/MenuBarPainter.h"
#include "ui/framework/Splitter.h"
#include "ui/framework/Window.h"
#include "ui/framework/WindowIcon.h"
#include "ui/infobar/FetchFailureNotice.h"
#include "ui/infobar/Infobar.h"
#include "ui/infobar/RemovalsNotice.h"
#include "ui/inspector/InspectorPanel.h"
#include "ui/inspector/TrackPages.h"
#include "ui/log/LogPanel.h"
#include "ui/main/MainLayout.h"
#include "ui/main/MatchChoices.h"
#include "ui/main/MissingFileChoices.h"
#include "ui/main/StateRows.h"
#include "ui/main/StateRowsWorker.h"
#include "ui/main/WindowPlacement.h"
#include "ui/playlists/PlaylistPanel.h"
#include "ui/playlists/PlaylistRow.h"
#include "ui/statusbar/MainStatusBar.h"
#include "ui/sync/SyncBoard.h"
#include "ui/toolbar/MainToolbar.h"
#include "ui/tools/ToolBoard.h"
#include "ui/tracks/TrackPanel.h"
#include "ui/welcome/WelcomePanel.h"

namespace westie::ui {

class MainWindow final : public framework::Window {
public:
    MainWindow(
            core::SettingsStore& settings_store,
            core::Settings settings,
            core::Library& library,
            CoreEventQueue& events,
            core::ToolManager& tools,
            core::PlaylistLookup& lookup,
            core::SyncEngine& sync,
            core::CandidateSearch& candidate_search,
            const platform::TextNormalizer& normalizer,
            core::Log& logger
    );

    void show(int show_command) override;

protected:
    LRESULT handle_message(UINT message, WPARAM wparam, LPARAM lparam) override;

private:
    // What the panels' layout depends on besides the window's size and the splitters
    struct ShownPanels {
        bool notice = false;
        // Or the welcome screen in their place
        bool tracks = false;

        bool operator==(const ShownPanels&) const = default;
    };

    static const framework::WindowClass& window_class();

    void attach_menu();
    void apply_dpi(framework::Dpi dpi);
    void show_track_counts(const core::State& state);
    void change_library_folder(const std::filesystem::path& folder);
    bool has_playlists() const;
    std::optional<std::string> added_playlist_name(const core::PlaylistLink& link) const;
    void add_playlist();
    void select_playlist(std::optional<std::string> key);
    void show_scope();
    void show_inspector();
    void show_playlists();
    void show_state_rows(StateRows rows);
    void request_state_rows();
    void on_state_rows();
    void show_outdated_state();
    void on_timer(WPARAM timer);
    void show_run();
    void save_state() const;
    MainLayout current_layout() const;
    ShownPanels shown_panels() const;
    void layout_moved_panels();
    void layout_panels();
    CommandState command_state() const;
    void update_commands();
    void run_command(CommandId command);
    void sync_playlist(const std::string& key);
    void sync_all();
    std::optional<PlaylistRow> selected_row() const;
    void show_playlist_menu(POINT screen);
    void show_track_menu(POINT screen);
    void on_track_double_click();
    void go_to(const core::LogSubject& subject);
    void remove_playlist();
    void confirm_match();
    void choose_match();
    ChooseMatchEnd run_choose_match(MatchChoice choice, bool next);
    void offer_choices();
    void open_choices();
    bool choice_held_back() const;
    void offer_missing_files();
    void open_missing_files();
    void open_library_folder() const;
    void open_log_folder() const;
    void open_playlist_page() const;
    void copy_playlist_link() const;
    void toggle_log();
    void show_log();
    bool shows_notice() const;
    void on_notice_action();
    void dismiss_notice();
    void review_removed();
    void show_settings();
    void show_tools();
    void on_core_events();
    std::vector<TrackRow> selected_tracks_in(std::initializer_list<StatusTab> tabs) const;
    void retry_selected();
    void exclude_selected();
    void include_selected();
    void keep_selected();
    void delete_selected();
    void show_selected_in_folder() const;
    void show_selected_in_log();
    TrackPages selected_track_pages() const;
    void open_page(const std::optional<std::wstring>& url) const;
    void apply_event(const core::ToolsRunChanged& event);
    void apply_event(const core::ToolStatus& status);
    void apply_event(const core::ToolsChecked& event);
    void apply_event(const core::PlaylistLookedUp& event);
    void apply_event(const core::SyncQueued& event);
    void apply_event(const core::PlaylistFetching& event);
    void apply_event(const core::PlaylistPageFetched& event);
    void apply_event(const core::PlaylistFetched& event);
    void apply_event(const core::PlaylistFetchFailed& event);
    void apply_event(const core::TracksQueued& event);
    void apply_event(const core::TrackMatching& event);
    void apply_event(const core::DownloadsQueued& event);
    void apply_event(const core::TrackDownloading& event);
    void apply_event(const core::TrackProgress& event);
    void apply_event(const core::DownloadsWaiting& event);
    void apply_event(const core::TrackStatusChanged& event);
    void apply_event(const core::TracksMerged& event);
    void apply_event(const core::SyncFinished& event);
    void apply_event(const core::CandidateSearchResults& results);
    void apply_event(const core::FilesMissing& event);
    void apply_event(const core::LogLine& line);
    void on_command(WPARAM wparam, LPARAM lparam);
    void on_activate(WORD state);
    void on_init_menu_popup(HMENU menu, bool window_menu) const;
    LRESULT on_draw_item(const DRAWITEMSTRUCT& item) const;
    void on_playlists_splitter_drag(int left);
    void on_inspector_splitter_drag(int left);
    void on_log_splitter_drag(int top);
    void on_get_min_max_info(MINMAXINFO& info) const;
    void on_dpi_changed(UINT dpi, const RECT& suggested);
    void on_setting_change(WPARAM setting);
    LRESULT on_non_client_paint(UINT message, WPARAM wparam, LPARAM lparam);
    void on_destroy();

    core::SettingsStore& settings_store_;
    core::Settings settings_;
    core::Library& library_;
    CoreEventQueue& events_;
    core::ToolManager& tools_;
    core::PlaylistLookup& lookup_;
    core::SyncEngine& sync_;
    core::CandidateSearch& candidate_search_;
    const platform::TextNormalizer& normalizer_;
    core::Log& logger_;
    ToolBoard tool_board_;
    SyncBoard sync_board_;
    WindowPlacement placement_;
    framework::WindowIcon icon_;
    framework::MenuBarPainter menu_bar_;
    framework::FontSet fonts_;
    MainToolbar toolbar_;
    Infobar infobar_;
    PlaylistPanel playlists_;
    framework::Splitter playlists_splitter_;
    TrackPanel tracks_;
    WelcomePanel welcome_;
    framework::Splitter inspector_splitter_;
    InspectorPanel inspector_;
    framework::Splitter log_splitter_;
    LogPanel log_;
    MainStatusBar status_bar_;
    PanelState panels_;
    framework::FocusMemory focus_;
    TrackCounts track_counts_;
    RemovalsNotice removals_;
    FetchFailureNotice fetch_failure_;
    // A playlist's key, or nothing while All tracks is selected
    std::optional<std::string> selected_playlist_;
    // The playlists as the state last showed them, before the update's progress is marked on them
    std::vector<PlaylistRow> playlist_rows_;
    // Set by the events, so a batch of them shows the state, or only the update's progress, once
    bool state_outdated_ = false;
    bool run_outdated_ = false;
    // A playlist or a page of one was fetched, which shows at once
    bool fetched_ = false;
    std::chrono::steady_clock::time_point state_shown_at_{};
    bool state_timer_set_ = false;
    std::optional<ShownPanels> laid_out_;
    // Raised whenever the window makes rows itself, so the worker's rows of an earlier request don't replace them
    std::uint64_t rows_generation_ = 0;
    // Only while they're open, so tool, look-up and search events can reach them
    std::optional<SettingsDialog> settings_dialog_;
    std::optional<AddPlaylistDialog> add_playlist_dialog_;
    std::optional<ChooseMatchDialog> choose_match_dialog_;
    framework::Size choose_match_dips_ = ChooseMatchDialog::DefaultWindowDips;
    // The tracks an update left for Choose a match to open by itself
    MatchChoices match_choices_;
    bool choices_posted_ = false;
    // It opened by itself, so tracks that come to wait show Next
    bool choosing_by_itself_ = false;
    // The tracks whose files the start or an update found gone, for the Missing files dialog
    MissingFileChoices missing_files_;
    bool missing_files_posted_ = false;
    // Last, so its thread is joined before the rest goes
    StateRowsWorker state_rows_worker_;
};

}
