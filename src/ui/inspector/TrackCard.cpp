#include "ui/inspector/TrackCard.h"

#include <algorithm>
#include <format>
#include <ranges>
#include <utility>
#include <vector>

#include "ResourceIds.h"
#include "core/tagging/Tagger.h"
#include "platform/win32/Utf16.h"
#include "platform/win32/Win32Error.h"
#include "ui/inspector/CardLayout.h"
#include "ui/inspector/DoubtList.h"
#include "ui/inspector/TrackStatusText.h"
#include "ui/tracks/RowStatusText.h"

namespace westie::ui {

namespace {

constexpr int LineDips = 16;
constexpr int TitleLineDips = 20;
constexpr int CoverDips = 144;
constexpr int ArtistsGapDips = 1;
constexpr int StatusGapDips = 7;
constexpr int ExplanationGapDips = 3;
constexpr int ReasonGapDips = 8;
constexpr int ErrorGapDips = 2;
constexpr int FileGapDips = 7;
constexpr int ShowInFolderGapDips = 8;
constexpr IconTextStyle StatusStyle{.gap_dips = 6, .line_dips = 16};

}

TrackCard::TrackCard(HWND parent, InspectorEvents events, std::function<void()> on_height_change) :
        Panel(parent, L"Track card"),
        events_(std::move(events)),
        on_height_change_(std::move(on_height_change)),
        cover_(hwnd()),
        title_(hwnd(), L"", {.wrap = true}),
        artists_(hwnd(), L"", {.wrap = true}),
        album_(hwnd(), L"", {.color = framework::TextColor::Gray}),
        status_section_(hwnd(), L"Status"),
        status_(hwnd(), StatusStyle),
        explanation_(hwnd(), L"", {.color = framework::TextColor::Gray, .wrap = true}),
        doubts_(hwnd(), L"", {.color = framework::TextColor::Warning, .wrap = true}),
        reason_(hwnd(), L"", {.color = framework::TextColor::Error}),
        error_(hwnd(), L"", {.color = framework::TextColor::Gray, .wrap = true, .break_words = true}),
        more_(hwnd(), [this](std::size_t) { toggle_error(); }),
        choose_(hwnd(), {.text = L"Choose match…", .command = std::to_underlying(CommandId::ChooseMatch)}),
        exclude_(hwnd(), {.text = L"Exclude", .command = std::to_underlying(CommandId::Exclude)}),
        include_(hwnd(), {.text = L"Include again", .command = std::to_underlying(CommandId::IncludeAgain)}),
        retry_(hwnd(), {.text = L"Retry", .command = std::to_underlying(CommandId::Retry)}),
        keep_(hwnd(), {.text = L"Keep", .command = std::to_underlying(CommandId::Keep)}),
        delete_(hwnd(), {.text = L"Delete file…", .command = std::to_underlying(CommandId::DeleteFiles)}),
        source_section_(hwnd(), L"Source"),
        first_source_key_(hwnd(), L"", {.color = framework::TextColor::Gray}),
        first_source_(hwnd(), [this] { open_source(0); }),
        second_source_key_(hwnd(), L"", {.color = framework::TextColor::Gray}),
        second_source_(hwnd(), [this] { open_source(1); }),
        playlists_key_(hwnd(), L"Playlists", {.color = framework::TextColor::Gray}),
        playlists_(hwnd(), [this](std::size_t index) { select_playlist(index); }),
        no_playlists_(hwnd(), L"None", {.color = framework::TextColor::Gray}),
        key_key_(hwnd(), L"Key", {.color = framework::TextColor::Gray}),
        key_(hwnd(), L""),
        audio_(hwnd(), events_.on_open_url),
        file_section_(hwnd(), L"File"),
        file_(hwnd(), L"Not downloaded yet.", {.color = framework::TextColor::Gray}),
        file_name_key_(hwnd(), L"Name", {.color = framework::TextColor::Gray}),
        file_name_(hwnd(), L""),
        show_in_folder_(hwnd(), {.text = L"Show in folder", .command = std::to_underlying(CommandId::ShowInFolder)}) {}

int TrackCard::height_for(int width) const {
    return arrange(width, nullptr);
}

void TrackCard::apply_dpi(framework::Dpi dpi, const framework::FontSet& fonts) {
    cover_.apply_dpi(dpi);
    title_.set_font(fonts.title().handle());
    status_.apply_dpi(dpi, fonts.semibold());
    for (SectionTitle* section : {&status_section_, &source_section_, &file_section_}) {
        section->set_font(fonts.semibold().handle());
    }
    for (framework::Label* label : {
             &artists_, &album_, &explanation_, &doubts_, &reason_, &first_source_key_, &second_source_key_, &playlists_key_, &no_playlists_, &key_key_, &key_,
             &file_, &file_name_key_, &file_name_,
         }) {
        label->set_font(fonts.regular().handle());
    }
    error_.set_font(fonts.regular().handle());
    more_.set_font(fonts.regular().handle());
    for (framework::Button* button : {&choose_, &exclude_, &include_, &retry_, &keep_, &delete_, &show_in_folder_}) {
        button->apply_dpi(dpi, fonts.regular());
    }
    audio_.apply_dpi(fonts);
    first_source_.apply_dpi(dpi, fonts.regular());
    second_source_.apply_dpi(dpi, fonts.regular());
    playlists_.set_font(fonts.regular().handle());
    line_height_ = std::max(dpi.scale(LineDips), fonts.regular().line_height());
    title_line_height_ = std::max(dpi.scale(TitleLineDips), fonts.title().line_height());
    layout();
}

void TrackCard::set_contents(const TrackDetails& track) {
    title_.set_text(track.row.title);
    artists_.set_text(track.row.artists);
    if (track.row.album.empty()) {
        album_.set_text(L"No album yet");
    } else {
        album_.set_text(track.year ? std::format(L"{} ({})", track.row.album, *track.year) : track.row.album);
    }
    show_cover(track.file);
    if (track.row.duplicate_of) {
        status_.set(track.row.counts_as == StatusTab::Synced ? IDI_DUPLICATE_SYNCED : IDI_DUPLICATE, row_status_word(track.row));
        explanation_.set_text(duplicate_explanation(*track.row.duplicate_of));
    } else {
        status_.set(status_icon(track.row.status), row_status_word(track.row));
        explanation_.set_text(status_explanation(track.row.status, track.failure));
    }
    doubts_.set_text(doubt_list(track.match));
    reason_.set_text(failure_reason(track.failure));
    // Another track's card starts folded; the same track's stays as it was through refreshes
    if (track.row.key != track_.row.key) {
        error_open_ = false;
    }
    error_text_ = error_text(track.error);
    show_error();

    bool several = track.sources.size() > 1;
    source_section_.set_text(several ? L"Sources" : L"Source");
    first_source_key_.set_text(several ? L"Listed on" : L"Source");
    if (!track.sources.empty()) {
        first_source_.set_source(track.sources[0].type);
    }
    if (several) {
        second_source_.set_source(track.sources[1].type);
    }
    playlists_.set_links(track.playlists | std::views::transform(&TrackPlaylist::name) | std::ranges::to<std::vector>());
    key_.set_text(platform::win32::to_utf16(track.row.key));
    audio_.set_contents(track);
    file_name_.set_text(track.file.filename().wstring());
    track_ = track;
    layout();
}

LRESULT TrackCard::handle_message(UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_SIZE:    layout(); return 0;
    case WM_COMMAND: on_command(wparam); return 0;
    default:         return Panel::handle_message(message, wparam, lparam);
    }
}

int TrackCard::arrange(int width, framework::DeferredPositions* positions) const {
    framework::Dpi dpi = framework::Dpi::of(hwnd());
    CardLayout layout(dpi, width, line_height_, positions);
    layout.cover(cover_.hwnd(), dpi.scale(CoverDips));
    layout.block(title_.hwnd(), 0, std::max(title_line_height_, title_.height_for(width)));
    layout.block(artists_.hwnd(), dpi.scale(ArtistsGapDips), std::max(line_height_, artists_.height_for(width)));
    layout.block(album_.hwnd(), 0, line_height_);

    layout.section(status_section_.hwnd());
    layout.block(status_.hwnd(), dpi.scale(StatusGapDips), status_.height());
    bool review = track_.row.status == StatusTab::NeedsReview;
    // A duplicate explains whose duplicate it is instead
    bool doubts = review && !track_.row.duplicate_of;
    const framework::Label& explanation = doubts ? doubts_ : explanation_;
    layout.hide((doubts ? explanation_ : doubts_).hwnd());
    layout.block(explanation.hwnd(), dpi.scale(ExplanationGapDips), explanation.height_for(width));
    if (track_.failure != core::TrackFailure::None) {
        layout.block(reason_.hwnd(), dpi.scale(ReasonGapDips), line_height_);
    } else {
        layout.hide(reason_.hwnd());
    }
    // The searched queries say nothing that helps choose a match, and a missing file's name is the error
    bool error_box = track_.failure != core::TrackFailure::None && track_.failure != core::TrackFailure::NoMatch && track_.failure != core::TrackFailure::Missing;
    if (error_box && !error_text_.first_sentence.empty()) {
        layout.block(error_.hwnd(), dpi.scale(ErrorGapDips), error_.height_for(width));
    } else {
        layout.hide(error_.hwnd());
    }
    if (error_box && !error_text_.rest.empty()) {
        layout.block(more_.hwnd(), dpi.scale(ErrorGapDips), line_height_);
    } else {
        layout.hide(more_.hwnd());
    }
    arrange_actions(layout);


    layout.section(source_section_.hwnd());
    layout.row_if(!track_.sources.empty(), first_source_key_.hwnd(), first_source_.hwnd());
    layout.row_if(track_.sources.size() > 1, second_source_key_.hwnd(), second_source_.hwnd());
    bool listed = !track_.playlists.empty();
    layout.row(playlists_key_.hwnd(), listed ? playlists_.hwnd() : no_playlists_.hwnd());
    layout.hide(listed ? no_playlists_.hwnd() : playlists_.hwnd());
    layout.row(key_key_.hwnd(), key_.hwnd());

    audio_.arrange(layout);

    layout.section(file_section_.hwnd());
    if (track_.file.empty()) {
        layout.block(file_.hwnd(), dpi.scale(FileGapDips), line_height_);
        layout.hide(file_name_key_.hwnd());
        layout.hide(file_name_.hwnd());
        layout.hide(show_in_folder_.hwnd());
    } else {
        layout.hide(file_.hwnd());
        layout.row(file_name_key_.hwnd(), file_name_.hwnd());
        layout.buttons({&show_in_folder_}, dpi.scale(ShowInFolderGapDips));
    }
    return layout.height();
}

// Such a track's entries are all ones the Matcher matches, so Choose match applies whenever the button shows, and the buttons are
// never disabled: a themed button fades in from the state it was last drawn in
void TrackCard::arrange_actions(CardLayout& layout) const {
    // Only a track without a file can be excluded
    if (track_.row.status == StatusTab::NeedsReview && track_.file.empty()) {
        show_actions(layout, {&choose_, &exclude_});
    } else if (track_.row.status == StatusTab::NeedsReview) {
        show_actions(layout, {&choose_});
    } else if (track_.failure == core::TrackFailure::NoMatch) {
        show_actions(layout, {&choose_, &exclude_, &retry_});
    } else if (track_.failure == core::TrackFailure::Missing) {
        show_actions(layout, {&retry_, &exclude_});
    } else if (track_.row.counts_as == StatusTab::Excluded) {
        show_actions(layout, {&include_, &choose_});
    } else if (track_.failure != core::TrackFailure::None) {
        show_actions(layout, {&retry_});
    } else if (track_.row.counts_as == StatusTab::Removed) {
        show_actions(layout, {&keep_, &delete_});
    } else if (track_.row.counts_as == StatusTab::Kept) {
        show_actions(layout, {&delete_});
    } else {
        show_actions(layout, {});
    }
}

void TrackCard::show_error() {
    bool open = error_open_ && !error_text_.rest.empty();
    error_.set_text(open ? error_text_.first_sentence + L" " + error_text_.rest : error_text_.first_sentence);
    more_.set_links({open ? L"Show less" : L"Show more"});
}

void TrackCard::toggle_error() {
    error_open_ = !error_open_;
    show_error();
    on_height_change_();
}

void TrackCard::show_actions(CardLayout& layout, std::initializer_list<const framework::Button*> shown) const {
    if (shown.size() > 0) {
        layout.buttons(shown);
    }
    for (const framework::Button* button : {&choose_, &exclude_, &include_, &retry_, &keep_, &delete_}) {
        if (!std::ranges::contains(shown, button)) {
            layout.hide(button->hwnd());
        }
    }
}

void TrackCard::layout() {
    RECT client;
    platform::win32::check(GetClientRect(hwnd(), &client), "GetClientRect");
    framework::DeferredPositions positions;
    arrange(client.right, &positions);
    positions.apply();
}

void TrackCard::on_command(WPARAM wparam) const {
    if (HIWORD(wparam) == BN_CLICKED) {
        events_.on_command(static_cast<CommandId>(LOWORD(wparam)));
    }
}

void TrackCard::open_source(std::size_t index) const {
    if (index < track_.sources.size()) {
        events_.on_open_url(track_.sources[index].url);
    }
}

// Read again only for another file, as the card is refreshed with every event of an update
void TrackCard::show_cover(const std::filesystem::path& file) {
    if (file == track_.file && shown_cover_) {
        return;
    }
    shown_cover_ = true;
    cover_.set_image(file.empty() ? std::nullopt : framework::GdiPlusImage::decode(core::read_cover(file)));
}

void TrackCard::select_playlist(std::size_t index) const {
    if (index < track_.playlists.size()) {
        events_.on_select_playlist(track_.playlists[index].key);
    }
}

}
