#include "includes/interactive.hpp"

#include <iostream>
#include <string>

#include "includes/colorise.hpp"
#include "includes/hendlers.hpp"

void interactiveMain() {
    std::string input;
    while (true) {
        std::cout << echo("<cyan> spark> <reset>");

        if (!std::getline(std::cin, input) || input == "exit") {
            break;
        }

        handle_command(input);
    }
}
