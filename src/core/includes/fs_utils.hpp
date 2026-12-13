#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "json_extern.hpp"

// Вспомогательные функции для работы с файловой системой и JSON.
//

uintmax_t count_size(std::filesystem::path path);
std::string format_size(std::uintmax_t bytes);
std::uintmax_t count_dir_size(const std::filesystem::path& dir);

namespace Config {

nlohmann::json read_json(const std::filesystem::path& path,
                         const char* not_found_error,
                         const char* parse_error);

void validate_name(const std::string& name);



std::filesystem::path safe_path(const std::filesystem::path& base,
                                const std::string& relative);

std::string read_file(const std::filesystem::path& path);

std::vector<std::string> list_entries(const std::filesystem::path& dir, bool directories);

std::string read_description(const std::filesystem::path& path,
                             const char* key,
                             const char* not_found);

} // namespace Config
