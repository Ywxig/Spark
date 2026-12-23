#pragma once

#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

// Журнал действий Spark с решением.
// Хранится в файле journal.log в корне директории решения.
namespace Journal {

struct Entry {
    std::time_t timestamp = 0;
    std::string action;
    std::string details;
};

// Путь к файлу журнала для директории решения.
std::filesystem::path journal_path(const std::filesystem::path& solution_dir);

// Добавляет запись в journal.log решения.
// Директория решения должна существовать.
void log_action(const std::filesystem::path& solution_dir,
                const std::string& action,
                const std::string& details = "");

// Читает записи журнала в порядке добавления.
// Отсутствующий журнал считается пустым.
std::vector<Entry> read_entries(const std::filesystem::path& solution_dir);

// Форматирует момент времени как "N min ago", "N hours ago" и т.п.
std::string time_ago(std::time_t moment, std::time_t now = std::time(nullptr));

// Разбирает метку времени журнала ("YYYY-MM-DD HH:MM:SS") и
// возвращает относительное время. При ошибке возвращает "unknown time".
std::string time_ago(const std::string& timestamp);

} // namespace Journal
