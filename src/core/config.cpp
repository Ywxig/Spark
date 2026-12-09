#include "includes/config.hpp"

#include <stdexcept>

#include "includes/fs_utils.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace Config {

fs::path executable_dir() {
    std::error_code ec;
    fs::path exe = fs::canonical("/proc/self/exe", ec);
    if (ec)
        throw std::runtime_error("ERROR_EXECUTABLE_PATH");
    return exe.parent_path();
}

} // namespace Config

using namespace Config;

AppConfig load_app_config() {
    json data = read_json(executable_dir() / "config.json", "CONFIG_NOT_FOUND", "CONFIG_PARSE_ERROR");
    if (data.empty())
        throw std::runtime_error("CONFIG_IS_EMPTY");

    if (!data.contains("SOLUTION_DIR") || !data["SOLUTION_DIR"].is_string())
        throw std::runtime_error("CONFIG_MISSING_SOLUTION_DIR");
    if (!data.contains("CODE_TEMPLATE_DIR") || !data["CODE_TEMPLATE_DIR"].is_string())
        throw std::runtime_error("CONFIG_MISSING_CODE_TEMPLATE_DIR");

    AppConfig config;
    config.solutions_dir = data["SOLUTION_DIR"].get<std::string>();
    config.templates_dir = data["CODE_TEMPLATE_DIR"].get<std::string>();
    config.open_cmd = data.value("OPEN_IN_IDE_CMD", "xdg-open");
    config.raw_json = data;
    return config;
}
