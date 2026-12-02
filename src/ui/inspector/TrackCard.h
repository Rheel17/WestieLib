#pragma once

#include <cstddef>
#include <filesystem>
#include <functional>
#include <initializer_list>

#include <windows.h>

#include "ui/framework/Button.h"
#include "ui/framework/DeferredPositions.h"
#include "ui/framework/Dpi.h"
#include "ui/framework/FontSet.h"
#include "ui/framework/Label.h"
#include "ui/framework/LinkLabel.h"
#include "ui/framework/Panel.h"
#include "ui/inspector/AudioRows.h"
#include "ui/inspector/CardLayout.h"
#include "ui/inspector/CoverArt.h"
#include "ui/inspector/ErrorText.h"
#include "ui/inspector/IconText.h"
#include "ui/inspector/InspectorEvents.h"
#include "ui/inspector/SectionTitle.h"
#include "ui/inspector/SourceLink.h"
#include "ui/inspector/TrackDetails.h"

namespace westie::ui {

class TrackCard final : public framework::Panel {
public:
    TrackCard(HWND parent, InspectorEvents events, std::function<void()> on_height_change);

    int height_for(int width) const;
    void apply_dpi(framework::Dpi dpi, const framework::FontSet& fonts);
    void set_contents(const TrackDetails& track);

protected:
    LRESULT handle_message(UINT message, WPARAM wparam, LPARAM lparam) override;

private:
    int arrange(int width, framework::DeferredPositions* positions) const;
    void arrange_actions(CardLayout& layout) const;
    void show_error();
    void toggle_error();
    void show_actions(CardLayout& layout, std::initializer_list<const framework::Button*> shown) const;
    void layout();
    void on_command(WPARAM wparam) const;
    void open_source(std::size_t index) const;
    void select_playlist(std::size_t index) const;
    void show_cover(const std::filesystem::path& file);

    InspectorEvents events_;
    std::function<void()> on_height_change_;
    CoverArt cover_;
    framework::Label title_;
    framework::Label artists_;
    framework::Label album_;
    SectionTitle status_section_;
    IconText status_;
    framework::Label explanation_;
    framework::Label doubts_;
    framework::Label reason_;
    framework::Label error_;
    framework::LinkLabel more_;
    framework::Button choose_;
    framework::Button exclude_;
    framework::Button include_;
    framework::Button retry_;
    framework::Button keep_;
    framework::Button delete_;
    SectionTitle source_section_;
    framework::Label first_source_key_;
    SourceLink first_source_;
    framework::Label second_source_key_;
    SourceLink second_source_;
    framework::Label playlists_key_;
    framework::LinkLabel playlists_;
    framework::Label no_playlists_;
    framework::Label key_key_;
    framework::Label key_;
    AudioRows audio_;
    SectionTitle file_section_;
    framework::Label file_;
    framework::Label file_name_key_;
    framework::Label file_name_;
    framework::Button show_in_folder_;
    TrackDetails track_;
    ErrorText error_text_;
    bool error_open_ = false;
    // Whether the cover of track_'s file shows, so the first one is read even without a file
    bool shown_cover_ = false;
    int line_height_ = 0;
    int title_line_height_ = 0;
};

}
