#include "includes/solutions.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <set>
#include <sstream>

#include "includes/colorise.hpp"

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

    fs::path solution_dir(const AppConfig& config, const std::string& name) {
        validate_name(name);
        return config.solutions_dir / name;
    }

    fs::path safe_path(const fs::path& base, const std::string& relative) {
        fs::path result = fs::weakly_canonical(base / relative);
        fs::path root = fs::weakly_canonical(base);

        auto mismatch = std::mismatch(root.begin(), root.end(), result.begin());
        if (mismatch.first != root.end())
            throw std::runtime_error("ERROR_PATH_IS_NOT_CORRECT");

        return result;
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

    std::string read_file(const fs::path& path) {
        std::ifstream file(path, std::ios::binary);
        std::ostringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

} // namespace Config

using namespace Config;

void import_dir_as_template(const AppConfig& config, const fs::path& dir) {
        using ojson = nlohmann::ordered_json; // сохраняет порядок ключей в выходном файле

        std::error_code ec;
        if (!fs::is_directory(dir, ec))
            throw std::runtime_error("ERROR_DIRECTORY_NOT_FOUND");

        fs::path root = fs::weakly_canonical(dir);
        std::string name = root.filename().string();
        validate_name(name);

        static const std::set<std::string> ignored = {".git", "node_modules", "__pycache__"};

        // собираем файлы и сортируем, чтобы результат был стабильным
        std::vector<fs::path> files;
        for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
             it != fs::recursive_directory_iterator(); ++it) {
            if (ignored.count(it->path().filename().string())) {
                it.disable_recursion_pending();
                continue;
            }
            std::error_code entry_error;
            if (it->is_regular_file(entry_error))
                files.push_back(it->path());
        }
        std::sort(files.begin(), files.end());

        ojson tree = ojson::object();
        ojson file_list = ojson::array();

        for (const auto& file : files) {
            std::string content = read_file(file);

            // бинарные файлы (не UTF-8) в json не положить, пропускаем
            try {
                (void)ojson(content).dump();
            } catch (const nlohmann::json::exception&) {
                std::cerr << echo("Skipped (not UTF-8): " + file.string()) << '\n';
                continue;
            }

            fs::path rel = fs::relative(file, root);

            ojson* node = &tree;
            for (const auto& part : rel) {
                ojson& child = (*node)[part.string()];
                if (child.is_null())
                    child = ojson::object();
                node = &child;
            }

            file_list.push_back({{"name", rel.generic_string()}, {"ctx", content}});
        }

        ojson result = {
            {"name", name},
            {"description", ""},
            {"CONFIGURATION", {{"language", ""}, {"version", "1.0"}, {"author", ""}}},
            {"TREE", tree},
            {"FILES", file_list}
        };

        fs::create_directories(config.templates_dir);
        fs::path out_path = config.templates_dir / (name + ".json");
        if (fs::exists(out_path))
            throw std::runtime_error("ERROR_TEMPLATE_ALREADY_EXISTS");

        std::ofstream out(out_path);
    out << result.dump(4);
}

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

std::vector<std::string> list_solutions(const AppConfig& config) {
    return list_entries(config.solutions_dir, true);
}

std::vector<std::string> list_templates(const AppConfig& config) {
    return list_entries(config.templates_dir, false);
}

std::string solution_description(const AppConfig& config, const std::string& name) {
    return read_description(config.solutions_dir / name / "config.json", "Description", "Solution config not found");
}

std::string template_description(const AppConfig& config, const std::string& name) {
    return read_description(config.templates_dir / name, "description", "Template not found");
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

    json solution_config;
    for (const auto& [key, value] : tmpl.items()) {
        if (key != "TREE" && key != "FILES")
            solution_config[key] = value;
    }

    std::ofstream file(dir / "config.json");
    file << solution_config.dump(4);
}

void open_solution(const AppConfig& config, const std::string& name) {
    fs::path src = solution_dir(config, name) / "_src_";

    std::cout << echo("Opening solution in IDE...") << '\n';
    std::system((config.open_cmd + " " + src.string()).c_str());
}

void delete_solution(const AppConfig& config, const std::string& name) {
    fs::remove_all(solution_dir(config, name));
}
