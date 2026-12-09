#include "includes/hendlers.hpp"

#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "includes/colorise.hpp"
#include "includes/solutions.hpp"

// Разбивает строку команды на токены по пробелам.
static std::vector<std::string> tokenize(const std::string& command) {
    std::vector<std::string> tokens;
    std::istringstream ss(command);
    std::string token;

    while (ss >> token) {
        tokens.push_back(token);
    }

    return tokens;
}

// Спрашивает подтверждение и читает ответ целой строкой.
// Так не остаётся "хвоста" в cin, который потом ломает интерактивный режим.
static bool confirm(const std::string& question) {
    std::cout << question << " (y/N)\n";

    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return false;
    }

    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

static int handle_open(const AppConfig& config, const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Error: open requires a solution name.\n";
        for (const auto& name : list_solutions(config))
            std::cout << echo(" <cyan> " + name + " <reset> - " + solution_description(config, name)) << '\n';
        return 1;
    }

    open_solution(config, tokens[1]);
    return 0;
}

static int handle_ls(const AppConfig& config, const std::vector<std::string>& tokens) {
    if (tokens.size() >= 2 && tokens[1] == "t") {
        for (const auto& name : list_templates(config))
            std::cout << echo(" <cyan> " + name + " <reset> - " + template_description(config, name)) << '\n';
    } else {
        for (const auto& name : list_solutions(config))
            std::cout << echo(" <cyan> " + name + " <reset> - " + solution_description(config, name)) << '\n';
    }

    return 0;
}

static int handle_create(const AppConfig& config, const std::vector<std::string>& tokens) {
    if (tokens.size() < 3) {
        std::cout << "Error: create requires <solution_name> and <template_name>.\n";
        for (const auto& name : list_templates(config))
            std::cout << echo(" <cyan> " + name + " <reset> - " + template_description(config, name)) << '\n';
        return 1;
    }

    std::cout << echo("Creating solution " + tokens[1] +
                      " from template " + tokens[2] + "...") << '\n';
    create_solution(config, tokens[1], tokens[2]);
    return 0;
}

static int handle_del(const AppConfig& config, const std::vector<std::string>& tokens) {
    if (tokens.size() < 2) {
        std::cout << "Error: delete requires a solution name.\n";
        return 1;
    }

    if (confirm("Are you sure you want to delete " + tokens[1] + "?")) {
        delete_solution(config, tokens[1]);
    }

    return 0;
}


static std::string resolve_command(const nlohmann::json& config_json, const std::string& token) {
    if (!config_json.contains("aliases") || config_json.at("aliases").is_null()) {
        return token;
    }

    const auto& aliases = config_json.at("aliases");
    if (!aliases.is_object()) {
        throw std::runtime_error("Expected JSON object at 'aliases'");
    }

    // Если токен уже является канонической командой
    if (aliases.contains(token)) {
        return token;
    }

    // Ищем токен внутри массива псевдонимов каждой команды
    for (auto it = aliases.begin(); it != aliases.end(); ++it) {
        const std::string& canonical = it.key();
        const auto& alias_list = it.value();

        if (!alias_list.is_array()) {
            throw std::runtime_error("Expected JSON array for aliases of '" + canonical + "'");
        }

        for (const auto& alias : alias_list) {
            if (alias.is_string() && alias.get<std::string>() == token) {
                return canonical;
            }
        }
    }

    return token;
}


int handle_command(const std::string& command) {
    std::vector<std::string> tokens = tokenize(command);
    if (tokens.empty()) {
        return 0;
    }

    try {
        const AppConfig config = load_app_config();

        // Подменяем псевдоним (например, "ls" -> "list", "del"/"rm" -> "delete")
        auto placeholder = config.raw_json;
        tokens[0] = resolve_command(placeholder, tokens[0]);
        const std::string& cmd = tokens[0];

        if (cmd == "open") {
            return handle_open(config, tokens);
        }
        if (cmd == "list") {
            return handle_ls(config, tokens);
        }
        if (cmd == "create") {
            return handle_create(config, tokens);
        }
        if (cmd == "delete") {
            return handle_del(config, tokens);
        }

        std::cout << echo("<red>Unknown command:<reset> " + cmd) << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cout << echo(error.what()) << '\n';
        return 1;
    }
}
