#include "includes/hendlers.hpp"

#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>

#include "includes/colorise.hpp"
#include "core/includes/config.hpp"
#include "core/includes/templates.hpp"
#include "core/includes/solutions.hpp"

using namespace std;

// Разбивает строку команды на токены по пробелам.
static vector<string> tokenize(const string& command) {
    vector<string> tokens;
    istringstream ss(command);
    string token;

    while (ss >> token) {
        tokens.push_back(token);
    }

    return tokens;
}

// Спрашивает подтверждение и читает ответ целой строкой.
// Так не остаётся "хвоста" в cin, который потом ломает интерактивный режим.
static bool confirm(const string& question) {
    cout << question << " (y/N)\n";

    string answer;
    if (!getline(cin, answer)) {
        return false;
    }

    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

static int handle_open(const AppConfig& config, const vector<string>& tokens) {
    if (tokens.size() < 2) {
        cout << "Error: open requires a solution name.\n";
        for (const auto& name : list_solutions(config))
            cout << echo(" <cyan> " + name + " <reset> - " + solution_description(config, name)) << '\n';
        return 1;
    }

    open_solution(config, tokens[1]);
    return 0;
}

static int handle_ls(const AppConfig& config, const vector<string>& tokens) {
    if (tokens.size() >= 2 && tokens[1] == "template") {
        for (const auto& name : list_templates(config))
            cout << echo(" <cyan> " + name + " <reset> - " + template_description(config, name)) << '\n';
    } else {
        for (const auto& name : list_solutions(config))
            cout << echo(" <cyan> " + name + " <reset> - " + solution_description(config, name)) << '\n';
    }

    return 0;
}

static int handle_create(const AppConfig& config, const vector<string>& tokens) {
    if (tokens.size() < 3) {
        cout << "Error: create requires <solution_name> and <template_name>.\n";
        for (const auto& name : list_templates(config))
            cout << echo(" <cyan> " + name + " <reset> - " + template_description(config, name)) << '\n';
        return 1;
    }

    cout << echo("Creating solution " + tokens[1] +
                      " from template " + tokens[2] + "...") << '\n';
    create_solution(config, tokens[1], tokens[2]);
    return 0;
}

static int handle_del(const AppConfig& config, const vector<string>& tokens) {
    if (tokens.size() < 2) {
        cout << "Error: delete requires a solution name.\n";
        return 1;
    }

    if (confirm("Are you sure you want to delete " + tokens[1] + "?")) {
        delete_solution(config, tokens[1]);
    }

    return 0;
}

static int handle_import(const AppConfig& config, const vector<string>& tokens) {
    filesystem::path dir(tokens[1]);

    import_dir_as_template(config, dir);

    return 0;
}

static int handle_config(const AppConfig& config, const vector<string>& tokens) {
    if (tokens.size() < 2) {
        cout << "Error: config requires a mode: view or open.\n";
        return 1;
    }

    const string& mode = tokens[1];
    const filesystem::path path = Config::executable_dir() / "config.json";

    if (mode == "view") {
        ifstream file(path);
        if (!file) {
            cout << echo("<red>Cannot read config:<reset> " + path.string()) << '\n';
            return 1;
        }

        cout << file.rdbuf();
        return 0;
    }

    if (mode == "open") {
        cout << echo("Opening config in editor...") << '\n';
        std::system((config.open_cmd + " " + path.string()).c_str());
        return 0;
    }

    cout << "Error: unknown config mode '" << mode << "'. Use view or open.\n";
    return 1;
}

static string resolve_command(const nlohmann::json& config_json, const string& token) {
    if (!config_json.contains("aliases") || config_json.at("aliases").is_null()) {
        return token;
    }

    const auto& aliases = config_json.at("aliases");
    if (!aliases.is_object()) {
        throw runtime_error("Expected JSON object at 'aliases'");
    }

    // Если токен уже является канонической командой
    if (aliases.contains(token)) {
        return token;
    }

    // Ищем токен внутри массива псевдонимов каждой команды
    for (auto it = aliases.begin(); it != aliases.end(); ++it) {
        const string& canonical = it.key();
        const auto& alias_list = it.value();

        if (!alias_list.is_array()) {
            throw runtime_error("Expected JSON array for aliases of '" + canonical + "'");
        }

        for (const auto& alias : alias_list) {
            if (alias.is_string() && alias.get<string>() == token) {
                return canonical;
            }
        }
    }

    return token;
}


int handle_command(const string& command) {
    vector<string> tokens = tokenize(command);
    if (tokens.empty()) {
        return 0;
    }

    try {
        const AppConfig config = load_app_config();

        // Подменяем псевдоним (например, "ls" -> "list", "del"/"rm" -> "delete")
        auto placeholder = config.raw_json;
        tokens[0] = resolve_command(placeholder, tokens[0]);
        const string& cmd = tokens[0];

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
        if (cmd == "import") {
            return handle_import(config, tokens);
        }
        if (cmd == "config") {
            return handle_config(config, tokens);
        }

        cout << echo("<red>Unknown command:<reset> " + cmd) << '\n';
        return 1;
    } catch (const exception& error) {
        cout << echo(error.what()) << '\n';
        return 1;
    }
}
