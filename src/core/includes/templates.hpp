#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "config.hpp"

std::vector<std::string> list_templates(const AppConfig& config);

std::string template_description(const AppConfig& config, const std::string& name);

void import_dir_as_template(const AppConfig& config, const std::filesystem::path& dir);
