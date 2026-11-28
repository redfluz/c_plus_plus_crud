#include "ui/TerminalApp.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <cstddef>
#include <string>
#include <utility>

using namespace ftxui;

namespace ui {
    TerminalApp::TerminalApp(UserRepository &repository) : repository_(repository) {
    }

    void TerminalApp::refreshList() {
        auto result = repository_.list();
        if (!result) {
            users_.clear();
            status_ = "Error: " + result.error();
            return;
        }
        users_ = std::move(*result);
        if (list_selected_ >= static_cast<int>(users_.size())) {
            list_selected_ = users_.empty() ? 0 : static_cast<int>(users_.size()) - 1;
        }
        status_ = "Listed " + std::to_string(users_.size()) + " user(s).";
    }

    void TerminalApp::prepareCreate() {
        editing_existing_ = false;
        editing_id_ = 0;
        name_.clear();
        age_.clear();
        field_selected_ = 0;
        status_ = "Enter the new user's details.";
        screen_ = Screen::Create;
    }

    void TerminalApp::prepareEdit() {
        if (users_.empty()) {
            return;
        }
        const auto &[id, name, age] = users_[static_cast<std::size_t>(list_selected_)];
        editing_existing_ = true;
        editing_id_ = id;
        name_ = name;
        age_ = std::to_string(age);
        field_selected_ = 0;
        status_ = "Editing user " + std::to_string(id) + ".";
        screen_ = Screen::Edit;
    }

    void TerminalApp::saveUser() {
        if (name_.empty()) {
            status_ = "Name cannot be empty.";
            return;
        }
        int age;
        try {
            age = std::stoi(age_);
        } catch (...) {
            status_ = "Age must be a number.";
            return;
        }

        if (editing_existing_) {
            const User user{.id = editing_id_, .name = name_, .age = age};
            if (auto result = repository_.update(user); !result) {
                status_ = "Error: " + result.error();
                return;
            }
            refreshList();
            status_ = "Updated user " + std::to_string(editing_id_) + ".";
            screen_ = Screen::Detail;
            return;
        }

        const User user{.name = name_, .age = age};
        auto result = repository_.create(user);
        if (!result) {
            status_ = "Error: " + result.error();
            return;
        }
        refreshList();
        status_ = "Created user with ID " + std::to_string(*result) + ".";
        screen_ = Screen::Menu;
    }

    void TerminalApp::deleteSelected() {
        if (users_.empty()) {
            return;
        }
        const std::uint64_t id = users_[static_cast<std::size_t>(list_selected_)].id;
        if (auto result = repository_.remove(id); !result) {
            status_ = "Error: " + result.error();
            screen_ = Screen::Detail;
            return;
        }
        refreshList();
        status_ = "Deleted user " + std::to_string(id) + ".";
        screen_ = Screen::List;
    }

    Element TerminalApp::render() const {
        Element body;
        std::string hint;

        switch (screen_) {
            case Screen::Menu: {
                Elements items;
                for (std::size_t i = 0; i < menu_entries_.size(); ++i) {
                    Element item = text((i == static_cast<std::size_t>(menu_selected_) ? "> " : "  ")
                                        + menu_entries_[i]);
                    if (i == static_cast<std::size_t>(menu_selected_)) {
                        item = item | bold | inverted;
                    }
                    items.push_back(item);
                }
                body = vbox({
                    text("User CRUD - Terminal UI") | bold | center,
                    separator(),
                    vbox(std::move(items)),
                });
                hint = "Up/Down: navigate   Enter: select   Q: quit";
                break;
            }

            case Screen::List: {
                Elements rows;
                rows.push_back(hbox({
                    text("ID") | bold | size(WIDTH, EQUAL, 10),
                    text("NAME") | bold | size(WIDTH, EQUAL, 36),
                    text("AGE") | bold,
                }));
                if (users_.empty()) {
                    rows.push_back(text("(no users yet)") | dim);
                } else {
                    for (std::size_t i = 0; i < users_.size(); ++i) {
                        const auto &[id, name, age] = users_[i];
                        Element row = hbox({
                            text(std::to_string(id)) | size(WIDTH, EQUAL, 10),
                            text(name) | size(WIDTH, EQUAL, 36),
                            text(std::to_string(age)),
                        });
                        if (i == static_cast<std::size_t>(list_selected_)) {
                            row = row | inverted;
                        }
                        rows.push_back(row);
                    }
                }
                body = vbox({
                    text("Users") | bold | center,
                    separator(),
                    vbox(std::move(rows)) | frame,
                });
                hint = "Up/Down: select user   Enter: open   Esc: menu";
                break;
            }

            case Screen::Detail: {
                if (users_.empty()) {
                    body = text("(no users yet)") | dim;
                    hint = "Esc: menu";
                    break;
                }
                const auto &[id, name, age] = users_[static_cast<std::size_t>(list_selected_)];
                Elements actions;
                for (int i = 0; i < 3; ++i) {
                    const char *labels[] = {"Edit user", "Delete user", "Back to list"};
                    Element item = text((i == detail_selected_ ? "> " : "  ") + std::string(labels[i]));
                    if (i == detail_selected_) {
                        item = item | bold | inverted;
                    }
                    actions.push_back(item);
                }
                body = vbox({
                    text("User details") | bold | center,
                    separator(),
                    hbox({text("ID: ") | bold, text(std::to_string(id))}),
                    hbox({text("Name: ") | bold, text(name)}),
                    hbox({text("Age: ") | bold, text(std::to_string(age))}),
                    separator(),
                    vbox(std::move(actions)),
                });
                hint = "Up/Down: choose action   Enter: confirm   Esc: back";
                break;
            }

            case Screen::Create:
            case Screen::Edit: {
                Elements lines;
                if (editing_existing_) {
                    lines.push_back(hbox({text("ID: ") | bold, text(std::to_string(editing_id_))}));
                }
                for (int i = 0; i < 4; ++i) {
                    const char *labels[] = {"Name", "Age", "Save", "Cancel"};
                    if (i < 2) {
                        const std::string value = (i == 0 ? name_ : age_) + "_";
                        Element line = hbox({
                            text(std::string(labels[i]) + ": "),
                            text(value),
                        });
                        if (i == field_selected_) {
                            line = line | inverted;
                        }
                        lines.push_back(line);
                    } else {
                        Element item = text((i == field_selected_ ? "> " : "  ") + std::string(labels[i]));
                        if (i == field_selected_) {
                            item = item | bold | inverted;
                        }
                        lines.push_back(item);
                    }
                }
                body = vbox({
                    text(editing_existing_ ? "Edit user" : "Create user") | bold | center,
                    separator(),
                    vbox(std::move(lines)),
                });
                hint = "Type into field   Tab/Up/Down: switch   Enter: activate   Esc: back";
                break;
            }

            case Screen::DeleteConfirm: {
                if (users_.empty()) {
                    body = text("(no users yet)") | dim;
                    hint = "Esc: back";
                    break;
                }
                const auto &[id, name, age] = users_[static_cast<std::size_t>(list_selected_)];
                Element yes = text(confirm_yes_ ? "> Yes" : "  Yes");
                Element no = text(confirm_yes_ ? "  No" : "> No");
                if (confirm_yes_) {
                    yes = yes | bold | inverted;
                } else {
                    no = no | bold | inverted;
                }
                body = vbox({
                    text("Delete this user?") | bold | center,
                    separator(),
                    hbox({text("ID: ") | bold, text(std::to_string(id))}),
                    hbox({text("Name: ") | bold, text(name)}),
                    hbox({text("Age: ") | bold, text(std::to_string(age))}),
                    separator(),
                    hbox({std::move(yes), text("    "), std::move(no)}),
                });
                hint = "Left/Right: choose   Enter: confirm   Esc: back";
                break;
            }
        }

        return vbox({
                   std::move(body),
                   separator(),
                   text("Status: " + status_),
                   text(hint) | dim,
               }) |
               border | size(WIDTH, LESS_THAN, 80) | center;
    }

    int TerminalApp::run() {
        menu_entries_ = {"List users", "Create user", "Quit"};

        App screen = App::FullscreenAlternateScreen();
        screen.TrackMouse(false);

        const auto view = CatchEvent(Renderer([this] { return render(); }), [&](const Event &event) {
            if (event == Event::Escape) {
                switch (screen_) {
                    case Screen::Menu:
                        screen.Exit();
                        break;
                    case Screen::List:
                        screen_ = Screen::Menu;
                        break;
                    case Screen::Detail:
                        screen_ = Screen::List;
                        break;
                    case Screen::Create:
                        screen_ = Screen::Menu;
                        break;
                    case Screen::Edit:
                    case Screen::DeleteConfirm:
                        screen_ = Screen::Detail;
                        break;
                }
                return true;
            }

            if (screen_ == Screen::Menu) {
                if (event == Event::ArrowUp) {
                    menu_selected_ = (menu_selected_ + 2) % 3;
                    return true;
                }
                if (event == Event::ArrowDown) {
                    menu_selected_ = (menu_selected_ + 1) % 3;
                    return true;
                }
                if (event == Event::Return) {
                    switch (menu_selected_) {
                        case 0:
                            list_selected_ = 0;
                            refreshList();
                            screen_ = Screen::List;
                            break;
                        case 1:
                            prepareCreate();
                            break;
                        case 2:
                            screen.Exit();
                            break;
                        default: break ;
                    }
                    return true;
                }
                if (event == Event::Character('q') || event == Event::Character('Q')) {
                    screen.Exit();
                    return true;
                }
                return false;
            }

            if (screen_ == Screen::List) {
                if (event == Event::ArrowUp) {
                    if (list_selected_ > 0) {
                        --list_selected_;
                    }
                    return true;
                }
                if (event == Event::ArrowDown) {
                    if (list_selected_ + 1 < static_cast<int>(users_.size())) {
                        ++list_selected_;
                    }
                    return true;
                }
                if (event == Event::Return && !users_.empty()) {
                    detail_selected_ = 0;
                    screen_ = Screen::Detail;
                    return true;
                }
                return false;
            }

            if (screen_ == Screen::Detail) {
                if (event == Event::ArrowUp) {
                    detail_selected_ = (detail_selected_ + 2) % 3;
                    return true;
                }
                if (event == Event::ArrowDown) {
                    detail_selected_ = (detail_selected_ + 1) % 3;
                    return true;
                }
                if (event == Event::Return) {
                    if (detail_selected_ == 0) {
                        prepareEdit();
                    } else if (detail_selected_ == 1) {
                        confirm_yes_ = true;
                        screen_ = Screen::DeleteConfirm;
                    } else {
                        screen_ = Screen::List;
                    }
                    return true;
                }
                return false;
            }

            if (screen_ == Screen::Create || screen_ == Screen::Edit) {
                if (event == Event::Tab || event == Event::ArrowDown) {
                    field_selected_ = (field_selected_ + 1) % 4;
                    return true;
                }
                if (event == Event::TabReverse || event == Event::ArrowUp) {
                    field_selected_ = (field_selected_ + 3) % 4;
                    return true;
                }
                if (event == Event::Backspace) {
                    if (field_selected_ == 0 && !name_.empty()) {
                        name_.pop_back();
                    } else if (field_selected_ == 1 && !age_.empty()) {
                        age_.pop_back();
                    }
                    return true;
                }
                if (event == Event::Return) {
                    if (field_selected_ == 2) {
                        saveUser();
                    } else if (field_selected_ == 3) {
                        screen_ = editing_existing_ ? Screen::Detail : Screen::Menu;
                    } else {
                        field_selected_ = (field_selected_ + 1) % 4;
                    }
                    return true;
                }
                if (event.is_character() && field_selected_ < 2) {
                    if (field_selected_ == 0) {
                        name_ += event.character();
                    } else {
                        age_ += event.character();
                    }
                    return true;
                }
                return false;
            }

            if (screen_ == Screen::DeleteConfirm) {
                if (event == Event::ArrowLeft || event == Event::ArrowRight ||
                    event == Event::ArrowUp || event == Event::ArrowDown) {
                    confirm_yes_ = !confirm_yes_;
                    return true;
                }
                if (event == Event::Return) {
                    if (confirm_yes_) {
                        deleteSelected();
                    } else {
                        screen_ = Screen::Detail;
                    }
                    return true;
                }
                return false;
            }

            return false;
        });

        screen.Loop(view);
        return 0;
    }
} // namespace ui
