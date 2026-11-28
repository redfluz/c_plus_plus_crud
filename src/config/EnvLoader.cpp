#include "config/EnvLoader.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <stdlib.h>
#define set_env(k, v) _putenv_s(k, v)
#else
#define set_env(k, v) setenv(k, v, 1)
#endif

void EnvLoader::load(const std::string &filename) {
    // Search the current directory first, then walk up a few levels.
    // IDEs such as CLion often run the binary from a build subdirectory.
    std::ifstream file;
    std::filesystem::path dir = std::filesystem::current_path();
    for (int level = 0; level < 4; ++level) {
        if (std::ifstream candidate(dir / filename); candidate.is_open()) {
            file = std::move(candidate);
            break;
        }
        if (!dir.has_parent_path() || dir == dir.parent_path()) {
            break;
        }
        dir = dir.parent_path();
    }

    if (!file.is_open()) {
        throw std::runtime_error("Failed to open .env file: " + filename);
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        if (auto eq_pos = line.find('='); eq_pos != std::string::npos) {
            std::string key = line.substr(0, eq_pos);
            std::string val = line.substr(eq_pos + 1);

            if (val.size() >= 2 && (val.front() == '"' || val.front() == '\'')) {
                val = val.substr(1, val.size() - 2);
            }
            set_env(key.c_str(), val.c_str());
        }
    }
}
