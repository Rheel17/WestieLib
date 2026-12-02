#include "ui/inspector/ErrorText.h"

#include <cwctype>
#include <optional>
#include <ranges>
#include <utility>

namespace westie::ui {

namespace {

constexpr std::wstring_view ErrorMark = L"ERROR:";
constexpr std::wstring_view SentenceEnd = L". ";

std::wstring_view last_error_line(std::wstring_view error) {
    std::optional<std::wstring_view> found;
    for (auto part : error | std::views::split(L'\n')) {
        if (std::wstring_view line(part.begin(), part.end()); line.starts_with(ErrorMark)) {
            found = line;
        }
    }
    return found.value_or(error);
}

std::wstring one_line(std::wstring_view text) {
    std::wstring line;
    for (wchar_t character : text) {
        bool space = std::iswspace(character) != 0;
        if (!space) {
            line += character;
        } else if (!line.empty() && line.back() != L' ') {
            line += L' ';
        }
    }
    if (!line.empty() && line.back() == L' ') {
        line.pop_back();
    }
    return line;
}

// "ERROR: [youtube] <id>: " goes, and so does a bare "ERROR: "
std::wstring_view without_prefix(std::wstring_view text) {
    if (!text.starts_with(ErrorMark)) {
        return text;
    }
    text.remove_prefix(ErrorMark.size());
    while (text.starts_with(L' ')) {
        text.remove_prefix(1);
    }
    if (!text.starts_with(L'[')) {
        return text;
    }
    std::size_t extractor = text.find(L"] ");
    if (extractor == std::wstring_view::npos) {
        return text;
    }
    std::wstring_view after = text.substr(extractor + 2);
    std::size_t id = after.find(L' ');
    return id != std::wstring_view::npos && id > 0 && after[id - 1] == L':' ? after.substr(id + 1) : after;
}

}

ErrorText error_text(std::wstring_view error) {
    std::wstring line = one_line(last_error_line(error));
    std::wstring text(without_prefix(line));
    std::size_t end = text.find(SentenceEnd);
    if (end == std::wstring::npos) {
        return {.first_sentence = std::move(text)};
    }
    return {.first_sentence = text.substr(0, end + 1), .rest = text.substr(end + SentenceEnd.size())};
}

}
