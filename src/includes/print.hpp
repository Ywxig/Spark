#pragma once

#include <string>
#include <vector>

#include "../core/includes/config.hpp"

// Печатает таблицу решений: имя | язык | суммарный размер | описание.
// Размер считается рекурсивно по всем файлам директории решения.
void print_solution_info_table(const AppConfig& config, const std::vector<std::string>& names);
