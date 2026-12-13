#pragma once

#include <string>
#include <vector>

#include "config.hpp"

std::vector<std::string> list_solutions(const AppConfig& config);

std::string solution_description(const AppConfig& config, const std::string& name);

std::string solution_language(const AppConfig& config, const std::string& name);

void create_solution(const AppConfig& config, const std::string& name, const std::string& template_name);

void open_solution(const AppConfig& config, const std::string& name);

void delete_solution(const AppConfig& config, const std::string& name);
