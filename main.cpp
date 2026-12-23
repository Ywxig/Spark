#include <iostream>
#include <string>
#include <fstream>

#include "src/includes/colorise.hpp"
#include "src/includes/data.hpp"
#include "src/includes/hendlers.hpp"
#include "src/core/includes/config.hpp"
#include "src/includes/interactive.hpp"


int main(int argc, char* argv[]) {
    if (argc < 2) {
        interactiveMain();
        return 0;
    }

    const std::string option = argv[1];

    if (option == "init") {
        std::string path = argc > 2 ? argv[2] : "default";
        std::cout << "Initializing Spark at: " << path << "\n";
        std::cout << "Executable directory: " << Config::executable_dir().string() << "\n";

        std::ofstream file(path, std::ios::app);
        if (file.is_open()) {
            file << "alias spark=\"" << Config::executable_dir().string() << "\"/main\n";
            file.close();
            std::cout << "Success!\n";
        } else {
            std::cerr << "Failed to open file\n";
        }
        return 0;
    }

    if (option == "-i") {
        std::cout << "Interactive mode...\n";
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
            " <yellow> config <reset> [open | show]                                       Open or View config file\n"
            "\n"
            " <yellow> scaffold <reset> <generator> <destination> [placeholder=value...]  Generate code from a template\n"
            " <yellow> scaffold <reset> <generator> [-p]                                  For show list of placeholders\n"
            " <yellow> scaffold <reset> <generator> [-s]                                  For show content of generator\n"
            "\n"
            " <yellow> size <reset> [name]                                                Show size of solutions\n"
            " <yellow> journal <reset> <name>                                              Show solution action journal\n"
            " <yellow> -i <reset> <operation>                                             Execute operation in interactive mode\n") << '\n';
        return 1;
    }

    // Собираем остаток аргументов в строку
    std::string command = option;
    for (int i = 2; i < argc; ++i) {
        command += ' ';
        command += argv[i];
    }

    // handle_command обрабатывает команду и возвращает код ошибки
    if (timer([&] { return handle_command(command); }) == 1) {
        return 1;
    }

    exit(0);

}
