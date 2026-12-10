#include "includes/templates.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

#include "../includes/colorise.hpp"
#include "includes/fs_utils.hpp"

namespace fs = std::filesystem;

using namespace Config;


std::vector<std::string> list_templates(const AppConfig& config) {
    return list_entries(config.templates_dir, false);
}

std::string template_description(const AppConfig& config, const std::string& name) {
    return read_description(config.templates_dir / name, "description", "Template not found");
}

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
