#include "ui/dialogs/MissingFilesDialog.h"

#include <algorithm>
#include <array>
#include <utility>

#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>

#include "ResourceIds.h"
#include "platform/win32/Win32Error.h"
#include "ui/framework/Dpi.h"

namespace westie::ui {

namespace {

constexpr int TitleWidthDips = 200;
constexpr int ArtistsWidthDips = 150;

constexpr std::array Answers = {IDOK, IDC_MISSING_NOW, IDC_MISSING_EXCLUDE, IDCANCEL};

enum class Column { Title, Artists, File };

void set_cell(HWND list, int item, Column column, const std::wstring& text) {
    LVITEMW cell{};
    cell.iSubItem = std::to_underlying(column);
    cell.pszText = const_cast<wchar_t*>(text.c_str());
    SendMessageW(list, LVM_SETITEMTEXTW, item, reinterpret_cast<LPARAM>(&cell));
}

}

MissingFilesDialog::MissingFilesDialog(std::vector<MissingFileRow> rows) : ModalDialog(IDD_MISSING_FILES), rows_(std::move(rows)) {}

MissingFilesChoice MissingFilesDialog::choose(HWND owner) {
    switch (show_modal(owner)) {
    case IDOK:                return MissingFilesChoice::NextUpdate;
    case IDC_MISSING_NOW:     return MissingFilesChoice::Now;
    case IDC_MISSING_EXCLUDE: return MissingFilesChoice::Exclude;
    default:                  return MissingFilesChoice::Later;
    }
}

INT_PTR MissingFilesDialog::handle_message(UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_INITDIALOG: on_init_dialog(); return TRUE;
    case WM_COMMAND:    on_command(LOWORD(wparam)); return TRUE;
    default:            return ModalDialog::handle_message(message, wparam, lparam);
    }
}

void MissingFilesDialog::on_command(int id) {
    if (std::ranges::contains(Answers, id)) {
        end(id);
    }
}

void MissingFilesDialog::on_init_dialog() {
    const wchar_t* text = rows_.size() == 1 ? L"This file is gone from the library folder:" : L"These files are gone from the library folder:";
    platform::win32::check(SetDlgItemTextW(hwnd(), IDC_MISSING_TEXT, text), "SetDlgItemTextW");
    HWND list = platform::win32::check(GetDlgItem(hwnd(), IDC_MISSING_LIST), "GetDlgItem");
    platform::win32::check_hresult(SetWindowTheme(list, L"Explorer", nullptr), "SetWindowTheme");
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
    add_columns(list);
    add_rows(list);
}

void MissingFilesDialog::add_columns(HWND list) const {
    framework::Dpi dpi = framework::Dpi::of(list);
    RECT client;
    platform::win32::check(GetClientRect(list, &client), "GetClientRect");
    int title_width = dpi.scale(TitleWidthDips);
    int artists_width = dpi.scale(ArtistsWidthDips);

    struct ColumnSpec {
        const wchar_t* title = nullptr;
        int width = 0;
    };
    // The file takes what the others leave, less the scroll bar that many rows bring
    std::array<ColumnSpec, 3> columns = {{
        {.title = L"Title", .width = title_width},
        {.title = L"Artists", .width = artists_width},
        {.title = L"File", .width = client.right - title_width - artists_width - GetSystemMetricsForDpi(SM_CXVSCROLL, dpi.value())},
    }};
    for (int index = 0; std::cmp_less(index, columns.size()); ++index) {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = const_cast<wchar_t*>(columns[index].title);
        column.cx = columns[index].width;
        if (ListView_InsertColumn(list, index, &column) == -1) {
            platform::win32::throw_last_error("LVM_INSERTCOLUMNW");
        }
    }
}

void MissingFilesDialog::add_rows(HWND list) const {
    for (int item = 0; std::cmp_less(item, rows_.size()); ++item) {
        const MissingFileRow& row = rows_[item];
        LVITEMW title{};
        title.mask = LVIF_TEXT;
        title.iItem = item;
        title.pszText = const_cast<wchar_t*>(row.title.c_str());
        if (ListView_InsertItem(list, &title) == -1) {
            platform::win32::throw_last_error("LVM_INSERTITEMW");
        }
        set_cell(list, item, Column::Artists, row.artists);
        set_cell(list, item, Column::File, row.file);
    }
}

}
