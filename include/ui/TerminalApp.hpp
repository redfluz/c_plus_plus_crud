#pragma once

#include "repository/UserRepository.hpp"
#include <ftxui/dom/elements.hpp>
#include <string>
#include <vector>

namespace ui {

class TerminalApp {
public:
    explicit TerminalApp(UserRepository& repository);

    int run();

private:
    enum class Screen {
        Menu,
        List,
        Detail,
        Create,
        Edit,
        DeleteConfirm
    };

    UserRepository& repository_;

    Screen screen_ = Screen::Menu;
    std::string status_ = "Ready.";

    std::vector<std::string> menu_entries_;
    int menu_selected_ = 0;

    std::vector<User> users_;
    int list_selected_ = 0;
    int detail_selected_ = 0;

    int field_selected_ = 0;
    bool editing_existing_ = false;
    std::uint64_t editing_id_ = 0;
    bool confirm_yes_ = true;

    std::string name_;
    std::string age_;

    [[nodiscard]] ftxui::Element render() const;

    void refreshList();
    void prepareCreate();
    void prepareEdit();
    void saveUser();
    void deleteSelected();
};

} // namespace ui
