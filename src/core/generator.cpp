// generator.cpp
#include "includes/generator.hpp"

#include "includes/fs_utils.hpp"

#include <cctype>
#include <fstream>
#include <stdexcept>
#include <unordered_set>

#include "includes/config.hpp"   // тот самый заголовок с namespace Config

namespace fs = std::filesystem;

namespace Generator {

static bool is_ident(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

pairOfPlaceholderValue get_pair(const std::string& pair) {
    size_t eq = pair.find('=');

    if (eq == std::string::npos)
        throw std::runtime_error("KEY=VALUE error: " + pair);
    if (eq == 0)
        throw std::runtime_error("Empty name of placeholder: " + pair);

    return { pair.substr(0, eq), pair.substr(eq + 1) };
}

std::vector<std::string> list_placeholders(const std::string& text) {
    std::vector<std::string> result;
    std::unordered_set<std::string> seen;

    const size_t n = text.size();
    size_t i = 0;
    while (i < n) {
        bool starts = text[i] == ':' && i + 1 < n && is_ident(text[i + 1]) &&
                      (i == 0 || (!is_ident(text[i - 1]) && text[i - 1] != ':'));
        if (!starts) {
            ++i;
            continue;
        }

        size_t j = i + 1;
        while (j < n && is_ident(text[j])) ++j;

        std::string name = text.substr(i, j - i);
        if (seen.insert(name).second)
            result.push_back(std::move(name));
        i = j;
    }
    return result;
}

std::string render(const std::string& text, const Params& params) {
    std::string out;
    out.reserve(text.size());

    const size_t n = text.size();
    size_t i = 0;
    while (i < n) {
        bool starts = text[i] == ':' && i + 1 < n && is_ident(text[i + 1]) &&
                      (i == 0 || (!is_ident(text[i - 1]) && text[i - 1] != ':'));
        if (!starts) {
            out += text[i++];
            continue;
        }

        size_t j = i + 1;
        while (j < n && is_ident(text[j])) ++j;

        auto it = params.find(text.substr(i, j - i));
        if (it != params.end()) out += it->second;
        else                    out.append(text, i, j - i);
        i = j;
    }
    return out;
}

void scaffold_file(const fs::path& tpl_file, const fs::path& out_file, const Params& params) {
    std::string data = Config::read_file(tpl_file);
    std::string rendered = render(data, params);

    if (!out_file.parent_path().empty())
        fs::create_directories(out_file.parent_path());

    std::ofstream out(out_file, std::ios::binary);
    if (!out)
        throw std::runtime_error("ERROR_CANNOT_WRITE_FILE: " + out_file.string());

    out << rendered;
}

void scaffold(const fs::path& tpl_dir, const fs::path& out_dir, const Params& params) {
    fs::create_directories(out_dir);

    for (const auto& entry : fs::recursive_directory_iterator(tpl_dir)) {
        std::string rel = entry.path().lexically_relative(tpl_dir).generic_string();

        // подставляем в путь, потом проверяем, что результат остался внутри out_dir
        fs::path dst = Config::safe_path(out_dir, render(rel, params));

        if (entry.is_directory()) {
            fs::create_directories(dst);
            continue;
        }

        fs::create_directories(dst.parent_path());
        std::string data = Config::read_file(entry.path());

        // бинарные файлы (есть нулевой байт) копируем без подстановки
        bool binary = data.find('\0') != std::string::npos;

        std::ofstream out(dst, std::ios::binary);
        out << (binary ? data : render(data, params));
    }
}

} // namespace Generator
