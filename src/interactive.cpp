#include "includes/interactive.hpp"

#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <string>
#include <algorithm>

#include "includes/colorise.hpp"
#include "includes/hendlers.hpp"
#include "includes/solutions.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

const AppConfig config = load_app_config();

void clearScreen() {
    std::cout << "\033c" << std::flush;
}

std::vector<std::string> list_entries(const std::string& dir_path) {
    std::vector<std::string> entries;

    std::error_code ec;
    if (!fs::is_directory(dir_path, ec)) {
        std::cerr << "Не директория или нет доступа: " << dir_path << '\n';
        return entries;
    }

    for (const auto& entry : fs::directory_iterator(dir_path)) {
        std::string name = entry.path().filename().string();
        if (entry.is_directory()) name += "/";
        entries.push_back(name);
    }
    std::sort(entries.begin(), entries.end());
    return entries;
}

static void print( const std::vector<std::string> entries, int id) {
    // const std::vector<std::string> entries = list_entries(path);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (static_cast<int>(i) == id) {
            std::cout << echo("<cyan> " + entries[i] + " <reset>") << '\n';
        } else {
            std::cout << " " << entries[i] << '\n';
        }
    }
}

void interactiveOpen() {
    termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt); // Сохраняем текущие настройки терминала
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO); // Отключаем буферизацию строк и эхо
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    std::vector<std::string> solutions = list_entries(config.solutions_dir);

    int id_ = 0;
    print(solutions, id_);
    char ch;

    //print("/home/dima/Documents/Spark/Spark/Solutions");
    while (read(STDIN_FILENO, &ch, 1) > 0) {
        clearScreen();
        if (ch == 27) break; // Код клавиши ESC w = 119 s = 115
        if (ch == 119) --id_;
        if (ch == 115) ++id_;
        if (ch == 10) {
            if (solutions.empty()) continue;

            std::string& name = solutions[id_];          // ссылка, копии нет
            if (!name.empty() && name.back() == '/') name.pop_back();

            clearScreen();
            std::cout << "OPEN: " << name << std::endl;
            open_solution(config, name);                 // const std::string& берёт ту же строку
        }
        print(solutions, id_);

        //std::cout << "Символ: " << ch << " | Код: " << static_cast<int>(ch) << '\n';
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt); // Обязательно восстанавливаем настройки

}
void interectiveCreate() {
    std::string solution_name;
    std::cout << "Enter name of solution >> ";
    std::cin >> solution_name;

    termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt); // Сохраняем текущие настройки терминала
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO); // Отключаем буферизацию строк и эхо
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    std::vector<std::string> templates = list_entries(config.templates_dir);

    int id_ = 0;
    print(templates, id_);
    char ch;

    while (read(STDIN_FILENO, &ch, 1) > 0) {
        clearScreen();
        if (ch == 27) break; // Код клавиши ESC w = 119 s = 115
        if (ch == 119) --id_;
        if (ch == 115) ++id_;
        if (ch == 10) {
            if (templates.empty()) continue;

            std::string& name = templates[id_];          // ссылка, копии нет

            clearScreen();
            std::cout << "CREATE: " << solution_name << std::endl;
            create_solution(config, solution_name, name);
            open_solution(config, solution_name);
            break;
        }
        print(templates, id_);

        //std::cout << "Символ: " << ch << " | Код: " << static_cast<int>(ch) << '\n';
    }

    // std::string temp;
}

void interactiveMain() {
    std::string input;
    while (true) {
        std::cout << echo("<cyan> spark> <reset>");

        if (!std::getline(std::cin, input) || input == "exit") {
            //break;
            exit(0);
        }

        handle_command(input);
    }
}
