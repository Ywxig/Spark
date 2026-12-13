#include <iostream>
#include <string>
#include <fstream>

#include "src/includes/colorise.hpp"
#include "src/includes/hendlers.hpp"
#include "src/core/includes/config.hpp"
#include "src/includes/interactive.hpp"


int main(int argc, char* argv[]) {
    if (argc < 2) {
        // если нет аргументов то пусть spark откроет интерактивный режим
        interactiveMain();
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

    if (option == "help" || option == "-h") {
        std::cout << echo(
            "Usage: " + std::string(argv[0]) + " <option> [args...]\n"
            "Options:\n"
            " <yellow> open <reset> <target>                                              Open a solution\n"
            " <yellow> list <reset> [template]                                            List solutions or templates\n"
            " <yellow> create <reset> <name> <template>                                   Create a solution\n"
            " <yellow> delete <reset> <name>                                              Delete a solution\n"
            " <yellow> import <reset> <operation>                                         Import dir with files as template for using in future\n"
            " <yellow> config <reset> [open | view]                                       Open or View config file\n"
            " <yellow> scaffold <reset> <generator> <destination> [placeholder=value...]  Generate code from a template\n"
            " <yellow> size <reset> [name]                                                Show size of solutions\n"
            " <yellow> -i <reset> <operation>                                             Execute operation in interactive mode\n") << '\n';
        return 1;
    }

    // Собираем команду обратно в строку и отдаём единому обработчику.
    std::string command = option;
    for (int i = 2; i < argc; ++i) {
        command += ' ';
        command += argv[i];
    }

    // handle_command сам печатает причину ошибки, поэтому здесь только код возврата.
    if (handle_command(command) == 1) {
        return 1;
    }

    exit(0);

}
