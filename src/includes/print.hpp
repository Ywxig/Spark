#pragma once

#include <string>
#include <vector>

#include "../core/includes/config.hpp"

// Печатает таблицу: имя директории решения и суммарный размер всех файлов в ней.
// Для каждой директории размер считается рекурсивно.
void print_sizes_table(const AppConfig& config, const std::vector<std::string>& names);
