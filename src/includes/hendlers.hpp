#pragma once

#include "../core/includes/solutions.hpp"
#include <string>

#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>

#include "../includes/colorise.hpp"
#include "../core/includes/config.hpp"
#include "../core/includes/templates.hpp"
#include "../core/includes/solutions.hpp"
#include "../core/includes/generator.hpp"
#include "../includes/print.hpp"

const AppConfig config = load_app_config();

// Выполняет одну команду приложения: open / ls / create / del.
// Возвращает 0 при успехе и 1 при ошибке.
// Используется и из main.cpp (CLI), и из interactive.cpp (интерактивный режим).
int handle_command(const std::string& command);
