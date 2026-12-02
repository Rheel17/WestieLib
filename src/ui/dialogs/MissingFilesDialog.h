#pragma once

#include <string>
#include <vector>

#include <windows.h>

#include "ui/framework/ModalDialog.h"

namespace westie::ui {

struct MissingFileRow {
    std::wstring title{};
    std::wstring artists{};
    std::wstring file{};
};

enum class MissingFilesChoice { NextUpdate, Now, Exclude, Later };

class MissingFilesDialog final : public framework::ModalDialog {
public:
    explicit MissingFilesDialog(std::vector<MissingFileRow> rows);

    MissingFilesChoice choose(HWND owner);

protected:
    INT_PTR handle_message(UINT message, WPARAM wparam, LPARAM lparam) override;

private:
    void on_init_dialog();
    void on_command(int id);
    void add_columns(HWND list) const;
    void add_rows(HWND list) const;

    std::vector<MissingFileRow> rows_;
};

}
