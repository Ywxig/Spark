#include "includes/fs_utils.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;
using json = nlohmann::json;

#include <cstdio>
#include <cstdint>
#include <string>

static bool validate_path(const fs::path& path) {
    std::string string_path = path.string();
    for (auto p : path) {
        if (p == ".." || path == path.root_path()) {
            std::cerr << "Error: CommandSizeOutOfBounds" ;
            exit(1);
        }
    }
    return true;
}

std::string format_size(std::uintmax_t bytes) {
    const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    int unit_idx = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unit_idx < 4) {
        size /= 1024.0;
        ++unit_idx;
    }

    char buf[64];
    if (unit_idx == 0) {
        std::snprintf(buf, sizeof(buf), "%llu B", static_cast<unsigned long long>(bytes));
    } else {
        std::snprintf(buf, sizeof(buf), "%.2f %s", size, units[unit_idx]);
    }
    return std::string(buf);
}

uintmax_t count_size(fs::path path) {
    validate_path(path);
    std::uintmax_t size = fs::file_size(path); // размер в байтах
    return (uintmax_t)size;
    return 0;
}

std::uintmax_t count_dir_size(const fs::path& dir) {
    validate_path(dir);
    std::uintmax_t total = 0;
    std::error_code ec;

    auto opts = fs::directory_options::skip_permission_denied;
    for (fs::recursive_directory_iterator it(dir, opts, ec), end; it != end; it.increment(ec)) {
        if (ec) {
            ec.clear();
            continue;
        }
        if (it->is_regular_file(ec) && !ec) {
            auto sz = it->file_size(ec);
            if (!ec) {
                total += sz;
            }
        }
        ec.clear();
    }

    return total;
}

namespace Config {

json read_json(const fs::path& path, const char* not_found_error, const char* parse_error) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error(not_found_error);

    json data;
    try {
        file >> data;
    } catch (const json::parse_error&) {
        throw std::runtime_error(parse_error);
    }
    return data;
}

void validate_name(const std::string& name) {
    fs::path path(name);
    if (name.empty() || path.filename() != path)
        throw std::runtime_error("ERROR_NAME_IS_NOT_CORRECT");
}

fs::path safe_path(const fs::path& base, const std::string& relative) {
    fs::path result = fs::weakly_canonical(base / relative);
    fs::path root = fs::weakly_canonical(base);

    auto mismatch = std::mismatch(root.begin(), root.end(), result.begin());
    if (mismatch.first != root.end())
        throw std::runtime_error("ERROR_PATH_IS_NOT_CORRECT");

    return result;
}

std::string read_file(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

std::vector<std::string> list_entries(const fs::path& dir, bool directories) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec))
        return {};

    std::vector<std::string> names;
    for (const auto& entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
        std::error_code entry_error;
        bool matches = directories ? entry.is_directory(entry_error) : entry.is_regular_file(entry_error);
        if (matches)
            names.push_back(entry.path().filename().string());
    }

    std::sort(names.begin(), names.end());
    return names;
}

std::string read_description(const fs::path& path, const char* key, const char* not_found) {
    if (!fs::exists(path))
        return not_found;

    try {
        std::ifstream file(path);
        json data;
        file >> data;

        if (data.contains(key) && data[key].is_string())
            return data[key].get<std::string>();
        return "No description";
    } catch (const std::exception&) {
        return "Error parsing description";
    }
}

} // namespace Config
