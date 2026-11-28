#include <exception>
#include <print>

#ifdef _WIN32
#include <io.h>
#define IS_INTERACTIVE_TTY(fd) (_isatty(fd) != 0)
#else
#include <unistd.h>
#define IS_INTERACTIVE_TTY(fd) (isatty(fd) != 0)
#endif

#include "config/EnvLoader.hpp"
#include "database/DbConnection.hpp"
#include "repository/UserRepository.hpp"
#include "ui/TerminalApp.hpp"

int main() {
    if (!IS_INTERACTIVE_TTY(0) || !IS_INTERACTIVE_TTY(1)) {
        std::println("This app needs an interactive terminal. Run it from a terminal window "
                     "(or enable terminal emulation in your IDE's run configuration).");
        return 1;
    }

    try {
        EnvLoader::load(".env");

        DbConnection db;
        UserRepository repo(db);
        ui::TerminalApp app(repo);
        return app.run();

    } catch (const std::exception& e) {
        std::println("Fatal error: {}", e.what());
        return 1;
    }
}
