cmake_minimum_required(VERSION 3.25)
project(cpp26_crud LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MariaDB/MySQL C client (for the repository layer).
find_package(PkgConfig REQUIRED)
pkg_check_modules(DB IMPORTED_TARGET mariadb)
if(NOT DB_FOUND)
    pkg_check_modules(DB REQUIRED IMPORTED_TARGET mysqlclient)
endif()

# FTXUI is fetched automatically, so the UI works on Windows, Linux and macOS
# without a system ncurses installation.
include(FetchContent)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(ftxui
    URL https://github.com/ArthurSonzogni/FTXUI/archive/refs/tags/v7.0.3.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(ftxui)

add_executable(app
    src/main.cpp
    src/config/EnvLoader.cpp
    src/database/DbConnection.cpp
    src/repository/UserRepository.cpp
    src/ui/TerminalApp.cpp
)

target_include_directories(app PRIVATE include ${DB_INCLUDE_DIRS})
target_link_libraries(app PRIVATE PkgConfig::DB ftxui::ftxui)
