#pragma once

#include <filesystem>
#include <string>

#include "../../includes/json_extern.hpp"

// Настройки приложения из config.json рядом с исполняемым файлом.
struct AppConfig {
    std::filesystem::path solutions_dir;
    std::filesystem::path templates_dir;
    std::string open_cmd;
    // Исходный config.json целиком: нужен для необязательных секций,
    // например "aliases".
    nlohmann::json raw_json;
};

namespace Config {
std::filesystem::path executable_dir();
}

AppConfig load_app_config();
