#pragma once

#include <string>
#include <string_view>

namespace westie::ui {

struct ErrorText {
    std::wstring first_sentence{};
    // Empty when the error says nothing more
    std::wstring rest{};
};

// A failure's error as the track card shows it: yt-dlp's last ERROR line without its prefix, or else the whole text,
// on one line
ErrorText error_text(std::wstring_view error);

}
