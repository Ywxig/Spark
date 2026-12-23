#include "includes/solutions.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include "../includes/colorise.hpp"
#include "../includes/journal.hpp"
#include "includes/fs_utils.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

using namespace Config;

namespace {

fs::path solution_dir(const AppConfig& config, const std::string& name) {
    validate_name(name);
    return config.solutions_dir / name;
}

void build_components_templates(const fs::path& dir, const json& template_component) {
    for (const auto& entry : template_component) {
        fs::path target = safe_path(dir, entry.at("name").get<std::string>());

        fs::create_directories(target.parent_path());

        std::ofstream file(target);
        if (!file)
            throw std::runtime_error("ERROR_CANNOT_CREATE_COMPONENT_FILE");

        file << entry.value("ctx", "");
    }
}

void build_tree(const json& tree, const fs::path& base) {
    for (const auto& [name, node] : tree.items()) {
        fs::path current = base / name;

        if (node.empty()) {
            fs::create_directories(current.parent_path());
            std::ofstream file(current);
        } else {
            fs::create_directories(current);
            build_tree(node, current);
        }
    }
}

} // namespace

std::vector<std::string> list_solutions(const AppConfig& config) {
    return list_entries(config.solutions_dir, true);
}

std::string solution_description(const AppConfig& config, const std::string& name) {
    const fs::path path = config.solutions_dir / name / "config.json";

    // В новых решениях ключи в нижнем регистре, в старых — с заглавной.
    std::string description = read_description(path, "description", "");
    if (description.empty() || description == "No description")
        description = read_description(path, "Description", "");

    if (description.empty() || description == "No description")
        return "No description";

    return description;
}

std::string solution_language(const AppConfig& config, const std::string& name) {
    const fs::path path = config.solutions_dir / name / "config.json";

    try {
        std::ifstream file(path);
        if (!file)
            return "unknown";

        json data;
        file >> data;

        for (const char* key : {"CONFIGURATION", "Configuration"}) {
            if (data.contains(key) && data[key].is_object() &&
                data[key].contains("language") && data[key]["language"].is_string()) {
                std::string language = data[key]["language"].get<std::string>();
                if (!language.empty())
                    return language;
            }
        }

        if (data.contains("language") && data["language"].is_string()) {
            std::string language = data["language"].get<std::string>();
            if (!language.empty())
                return language;
        }
    } catch (const std::exception&) {
    }

    return "unknown";
}

void create_solution(const AppConfig& config, const std::string& name, const std::string& template_name) {
    validate_name(name);

    json tmpl = read_json(config.templates_dir / template_name,
                          "ERROR_TEMPLATE_NOT_FOUND",
                          "ERROR_TEMPLATE_PARSE_ERROR");

    fs::path dir = config.solutions_dir / name;
    fs::path src = dir / "_src_";

    if (fs::exists(src))
        throw std::runtime_error("ERROR_SOLUTION_ALREADY_EXISTS");

    fs::create_directories(src);

    if (tmpl.contains("TREE"))
        build_tree(tmpl["TREE"], src);

    if (tmpl.contains("FILES")) {
        for (const auto& entry : tmpl["FILES"]) {
            fs::path target = safe_path(src, entry.at("name").get<std::string>());
            if (!fs::exists(target))
                throw std::runtime_error("ERROR_FILE_NOT_IN_TREE");

            std::ofstream file(target);
            file << entry.value("ctx", "");
        }
    }

    // Компоненты решения лежат не в _src_, а на уровень выше — в корне решения.
    if (tmpl.contains("TMPL_COMPONENT"))
        build_components_templates(dir, tmpl["TMPL_COMPONENT"]);

    json solution_config;
    for (const auto& [key, value] : tmpl.items()) {
        if (key != "TREE" && key != "FILES" && key != "TMPL_COMPONENT")
            solution_config[key] = value;
    }

    std::ofstream file(dir / "config.json");
    file << solution_config.dump(4);
    file.close();

    Journal::log_action(dir, "create", "template: " + template_name);
}

void open_solution(const AppConfig& config, const std::string& name) {
    fs::path dir = solution_dir(config, name);
    fs::path src = dir / "_src_";

    Journal::log_action(dir, "open", "opened in IDE");
    std::cout << echo("Opening solution in IDE...") << '\n';
    std::system((config.open_cmd + " " + src.string()).c_str());
}

void delete_solution(const AppConfig& config, const std::string& name) {
    fs::path dir = solution_dir(config, name);
    Journal::log_action(dir, "delete", "solution deleted");
    fs::remove_all(dir);
}
