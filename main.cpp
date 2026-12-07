#include <exception>
#include <iostream>
#include <string>
#include <fstream>

#include "src/includes/colorise.hpp"
#include "src/includes/hendlers.hpp"
#include "src/includes/solutions.hpp"
#include "src/includes/interactive.hpp"

// spark open <target>            - открыть решение
// spark ls [t]                   - показать решения или шаблоны
// spark create <name> <template> - создать решение
// spark del <name>               - удалить решение

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << echo(
            "Usage: " + std::string(argv[0]) + " <option> [args...]\n"
            "Options:\n"
            " <yellow> open <reset> <target>             Open a solution\n"
            " <yellow> ls <reset> [t]                    List solutions or templates\n"
            " <yellow> create <reset> <name> <template>  Create a solution\n"
            " <yellow> del <reset> <name>                Delete a solution") << '\n';
        return 1;
    }

    const std::string option = argv[1];

    // инициализация
    // пока что просто добавления аляса по адресу второго аргумента
    if (option == "init") {
            std::cout << "init spark to: " << (argc > 2 ? argv[2] : "default") << std::endl;

            // Пример добавления алиаса в файл (например, в example.txt или ваш конфиг оболочки)
            std::ofstream file(argv[2], std::ios::app);

            // Вызываем функцию executable_dir() из пространства имен Config и переводим в string
            std::cout << Config::executable_dir().string() << std::endl;

            if (file.is_open()) {
                // Исправлено экранирование кавычек для алиаса
                file << "alias spark=\"" << Config::executable_dir().string() << "/main\"\n";
                file.close();
                std::cout << "SUCCES!" << std::endl;
            } else {
                std::cerr << "Err!!!." << std::endl;
            }

            return 0;
        }

    if (option == "-i") {
        std::cout << "Open interactive mode..." << std::endl;
        if (argc > 2) {
            std::string command = argv[2];
            if (command == "open") {
                interactiveOpen();
            } else if (command == "create") {
                interectiveCreate();
            }
        }
        interactiveMain();
        return 0;
    }

    if (option != "open" && option != "ls" && option != "create" && option != "del") {
        std::cout << "Unknown option: " << option << '\n';
        return 1;
    }

    // Собираем команду обратно в строку и отдаём единому обработчику.
    std::string command = option;
    for (int i = 2; i < argc; ++i) {
        command += ' ';
        command += argv[i];
    }

    return handle_command(command);
}
