#pragma once

#include "../core/includes/solutions.hpp"
#include <string>

const AppConfig config = load_app_config();

// Выполняет одну команду приложения: open / ls / create / del.
// Возвращает 0 при успехе и 1 при ошибке.
// Используется и из main.cpp (CLI), и из interactive.cpp (интерактивный режим).
int handle_command(const std::string& command);
