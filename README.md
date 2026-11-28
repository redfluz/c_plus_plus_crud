# cpp26_crud

A small **C++26 terminal CRUD application** backed by MariaDB/MySQL. It uses a full-screen [FTXUI](https://github.com/ArthurSonzogni/FTXUI) interface and talks to an **existing `users` table** (it does not create tables).

## Requirements

- CMake 3.25+ and a C++26 compiler (AppleClang 21+, Clang 18+, GCC 14+, MSVC with `/std:c++latest`)
- `pkg-config`
- MariaDB/MySQL **C client** library and headers:
  - macOS: `brew install mariadb` (provides the `mariadb` pkg-config module and `<mysql.h>`)
  - Debian/Ubuntu: `sudo apt install libmariadb-dev`
  - Windows: see [Windows](#windows)
- An internet connection on the **first** CMake configure (FTXUI is downloaded automatically)
- A running MariaDB/MySQL server with a `users` table

> Note: the code uses the **C API** (`mysql_query`, `mysql_store_result`, ...). `mysql-connector-c++` is not used.

## Windows

The UI uses FTXUI, which supports Windows natively — no MinGW/MSYS2 is needed for the terminal UI itself. You still need a MariaDB/MySQL C client with a pkg-config module:

- **Recommended: WSL2.** Install Ubuntu under WSL2, add the Debian/Ubuntu packages above, and build normally. Everything works unchanged.
- **Native MSVC:** install `pkgconf` and a MariaDB Connector/C via [vcpkg](https://vcpkg.io/) (for example `vcpkg install pkgconf libmariadb`), then point `PKG_CONFIG_PATH` at their `.pc` files and run the normal CMake commands from a Developer PowerShell. FTXUI is fetched by CMake and builds with MSVC.

Other notes:

- Use **Windows Terminal** rather than the legacy console for the best rendering.
- `.env` loading uses `_putenv_s` on Windows, and the upward directory search works there too — keep `.env` in the project root.
- Only the **C** client library is needed; `mysql-connector-c++` is not used.

## Database

The app expects this table to already exist:

```sql
CREATE TABLE users (
    id   BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    age  INT UNSIGNED NOT NULL
);
```

## Configuration

Copy `.env.example` to `.env` in the project root and edit the values. The real `.env` is git-ignored; only the example is committed. It is searched for from the current directory upward, so running from `cmake-build-debug` (e.g. from CLion) also works:

```dotenv
DB_HOST=127.0.0.1
DB_PORT=3306
DB_USER=root
DB_PASS=
DB_NAME=testdb
```

Blank lines and lines starting with `#` are ignored; surrounding single or double quotes are stripped. Missing values fall back to `127.0.0.1`, `3306`, `root`, empty password and `testdb`.

## Build

```sh
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug
```

CMake downloads FTXUI v7.0.3 into `cmake-build-debug/_deps` on the first configure and builds it as part of the project. With CLion, just open the project folder — it configures the build automatically.

## Run

```sh
./cmake-build-debug/app
```

Run from the project root so `.env` is found. Startup errors (bad `.env`, connection failure) are printed before the UI opens.

### If you see empty boxes / garbled text in CLion

CLion's output console is not a real terminal unless terminal emulation is enabled. FTXUI needs one, so the escape sequences and box characters appear broken. Fix it via **Run → Edit Configurations… → app → check "Emulate terminal in output console"**, then rerun. Or just run the binary from a real terminal (Terminal.app, iTerm2, Windows Terminal).

The app detects a non-interactive console and prints an explanatory message instead of rendering garbage. The UI is also capped at 80 columns so it stays readable in wide terminals.

## Usage

The main menu has three options: **List users**, **Create user**, **Quit**.

Navigation flow:

```
Menu → List users → pick a user → User details → Edit user → Save
                                              ↘ Delete user → Yes/No
Menu → Create user → type name and age → Save
```

| Key | Action |
| --- | --- |
| ↑ / ↓ | Move the selection / choose an action / switch form fields |
| ← / → | Choose Yes or No on the delete confirmation |
| Tab | Switch to the next form field |
| Enter | Open the selected screen / activate the highlighted action |
| Letter keys / digits | Type into the name or age field |
| Backspace | Delete the last typed character |
| Esc | Go back one screen; quit when already at the menu |
| Q | Quit from the menu |

Editing and deleting are reached **from the user list**, not from the main menu. Results and errors appear on the status line at the bottom of each screen.

## Project layout

```
include/
  config/EnvLoader.hpp         .env loader
  database/DbConnection.hpp    RAII MySQL connection
  model/User.hpp               User struct
  repository/UserRepository.hpp CRUD declarations
  ui/TerminalApp.hpp           FTXUI screen declarations
src/
  config/EnvLoader.cpp
  database/DbConnection.cpp
  repository/UserRepository.cpp
  ui/TerminalApp.cpp
  main.cpp                     bootstrap only
CMakeLists.txt                 finds MariaDB, fetches FTXUI
```

## Modern C++ features used

| Feature | Where |
| --- | --- |
| `std::expected<T, E>` instead of exceptions | `UserRepository` — value or error in one return |
| Designated initializers `User{.id = ..., .name = ...}` | `UserRepository`, `TerminalApp` |
| `const auto` / type deduction | `mysql_fetch_row` result, query strings |
| `std::format` / `std::println` | SQL building and startup messages |
| `[[nodiscard]]` | `UserRepository` methods |
| RAII | `DbConnection` destructor closes the connection |
| Lambdas + `std::function` callbacks | FTXUI components, menu and form actions |
| Reference members, const methods | throughout |

## Notes

- The header include is `<mysql.h>` (not `<mysql/mysql.h>`) because Homebrew's `mariadb` pkg-config module points its include path directly at `.../include/mysql`.
- Repository errors are returned as strings and displayed in the UI status line rather than thrown.
- FTXUI is fetched from GitHub at configure time; after the first build, subsequent builds work offline.
