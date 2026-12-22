// generator.hpp
#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace Generator {

// Ключ = плейсхолдер целиком (":name"), значение = на что меняем.
using Params = std::unordered_map<std::string, std::string>;

struct pairOfPlaceholderValue {
    std::string placeholder;
    std::string value;
};

pairOfPlaceholderValue get_pair(const std::string& pair);

// Возвращает уникальные плейсхолдеры из текста в порядке их появления.
// Каждый элемент включает ведущее двоеточие, например ":name".
std::vector<std::string> list_placeholders(const std::string& text);

std::string render(const std::string& text, const Params& params);

// Разворачивает один файл-шаблон в указанный файл.
void scaffold_file(const std::filesystem::path& tpl_file,
                   const std::filesystem::path& out_file,
                   const Params& params);

void scaffold(const std::filesystem::path& tpl_dir,
              const std::filesystem::path& out_dir,
              const Params& params);

} // namespace Generator
