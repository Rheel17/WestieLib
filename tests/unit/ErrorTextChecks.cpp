#include <format>
#include <source_location>
#include <string>
#include <string_view>

#include "Checks.h"
#include "UnitChecks.h"
#include "platform/win32/Utf16.h"
#include "ui/inspector/ErrorText.h"

namespace westie::tests {

namespace {

void check_error(std::wstring_view error, std::wstring_view first, std::wstring_view rest, std::source_location where = std::source_location::current()) {
    ui::ErrorText text = ui::error_text(error);
    check(text.first_sentence == first && text.rest == rest,
          std::format("\"{}\" | \"{}\", expected \"{}\" | \"{}\"", platform::win32::to_utf8(text.first_sentence), platform::win32::to_utf8(text.rest),
                      platform::win32::to_utf8(first), platform::win32::to_utf8(rest)),
          where);
}

}

// The track card's error: yt-dlp's last ERROR line without its prefix, on one line, its first sentence apart
void check_error_texts() {
    // yt-dlp's bot check, as it writes it, two spaces around its links
    check_error(L"ERROR: [youtube] _cUM4SlY2_o: Sign in to confirm you’re not a bot. This helps protect our community. See  https://github.com/yt-dlp  for more.",
                L"Sign in to confirm you’re not a bot.", L"This helps protect our community. See https://github.com/yt-dlp for more.");
    // The output's last ERROR line, without the lines before it
    check_error(L"[youtube] Extracting URL: https://music.youtube.com/watch?v=abc\nWARNING: slow\nERROR: [youtube] abc: Video unavailable\r\n", L"Video unavailable", L"");
    check_error(L"ERROR: [youtube:tab] PLbroken1: Unable to download API page: HTTP Error 503: Service Unavailable",
                L"Unable to download API page: HTTP Error 503: Service Unavailable", L"");
    check_error(L"ERROR: unable to open for writing: [Errno 2]", L"unable to open for writing: [Errno 2]", L"");
    // Not yt-dlp's: as it is, a period inside a word ending no sentence
    check_error(L"Couldn't reach music.youtube.com: The server name or address could not be resolved",
                L"Couldn't reach music.youtube.com: The server name or address could not be resolved", L"");
    check_error(L"Couldn't tag the file.\nThe file is in use.", L"Couldn't tag the file.", L"The file is in use.");
    check_error(L"", L"", L"");
}

}
