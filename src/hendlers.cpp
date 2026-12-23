#include "includes/hendlers.hpp"
#include "includes/journal.hpp"
#include "core/includes/fs_utils.hpp"
#include "core/includes/generator.hpp"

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
        print_solution_info_table(config, list_solutions(config));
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

    if (mode == "show") {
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

// Ищет корень решения: каталог, в котором лежит _src_.
// Работает и когда команда запущена из _src_, и когда из его подкаталогов.
static filesystem::path solution_root() {
    filesystem::path dir = filesystem::current_path();

    for (filesystem::path p = dir; !p.empty(); p = p.parent_path()) {
        if (p.filename() == "_src_") {
            return p.parent_path();
        }
        if (filesystem::is_directory(p / "_src_")) {
            return p;
        }
        if (p == p.parent_path()) {
            break;
        }
    }

    return dir;
}

static int handle_scaffold(const vector<string>& tokens) {
    if (tokens.size() < 3) {
        cout << "Error: gen requires <generator> <destination | [show, placeholders]> [placeholder=value ...].\n";
        return 1;
    }

    const string& generator_name = tokens[1];
    const string& destination_arg = tokens[2];
    if (tokens[2] == "placeholders" || tokens[2] == "-p") {
        const filesystem::path generator = solution_root() / "components" /  generator_name;
        std::vector<std::string>placeholders = Generator::list_placeholders(Config::read_file(generator));
        for (auto placeholder : placeholders) {
            std::cout << placeholder << std::endl;
        }
        return 0;
    }

    if (tokens[2] == "show" || tokens[2] == "-s") {
        const filesystem::path generator = solution_root() / "components" /  generator_name;
        std::cout << Config::read_file(generator) << std::endl;
        return 0;
    }
    // Собираем все пары <плейсхолдер>=<значение>.
    // Пример: :name=Ywxig -> params[":name"] = "Ywxig"
    Generator::Params params;
    for (size_t i = 3; i < tokens.size(); ++i) {
        Generator::pairOfPlaceholderValue pair = Generator::get_pair(tokens[i]);

        string key = pair.placeholder;
        if (key.empty()) {
            throw runtime_error("Empty name of placeholder: " + tokens[i]);
        }
        if (key.front() != ':') {
            key.insert(key.begin(), ':');
        }

        params[key] = pair.value;
    }

    const filesystem::path generator = solution_root() / "components" /  generator_name;
    if (!filesystem::is_regular_file(generator)) {
        throw runtime_error("ERROR_GENERATOR_NOT_FOUND: " + generator.string());
    }

    // Плейсхолдеры можно использовать и в пути назначения,
    // например: src/:name.cpp
    const string destination = Generator::render(destination_arg, params);

    filesystem::path dest(destination);
    if (dest.is_relative()) {
        dest = filesystem::current_path() / dest;
    }

    // Если передан существующий каталог или путь заканчивается на '/',
    // используем имя генератора как имя файла (срезав .tpl/.tmpl/.template).
    error_code ec;
    bool dest_is_dir = filesystem::is_directory(dest, ec) ||
                       (!destination.empty() &&
                        (destination.back() == '/' || destination.back() == '\\'));

    if (dest_is_dir) {
        string file_name = generator.filename().string();
        for (const string& suffix : {string(".tpl"), string(".tmpl"), string(".template")}) {
            if (file_name.size() > suffix.size() &&
                file_name.compare(file_name.size() - suffix.size(), suffix.size(), suffix) == 0) {
                file_name.erase(file_name.size() - suffix.size());
                break;
            }
        }
        dest /= file_name;
    }

    Generator::scaffold_file(generator, dest, params);
    cout << echo("Generated: " + dest.string()) << '\n';

    const filesystem::path root = solution_root();
    if (filesystem::is_directory(root / "_src_")) {
        Journal::log_action(root, "scaffold",
                            "generator: " + generator_name + ", destination: " + dest.string());
    }
    return 0;
}

static int handle_journal(const AppConfig& config, const vector<string>& tokens) {
    if (tokens.size() < 2) {
        cout << "Error: journal requires a solution name.\n";
        for (const auto& name : list_solutions(config))
            cout << echo(" <cyan> " + name + " <reset> - " + solution_description(config, name)) << '\n';
        return 1;
    }

    Config::validate_name(tokens[1]);
    const filesystem::path dir = config.solutions_dir / tokens[1];
    if (!filesystem::is_directory(dir)) {
        cout << echo("<red>Solution not found:<reset> " + tokens[1]) << '\n';
        return 1;
    }

    const vector<Journal::Entry> entries = Journal::read_entries(dir);
    if (entries.empty()) {
        cout << "Journal is empty.\n";
        return 0;
    }

    for (const auto& entry : entries) {
        cout << echo(" <cyan>" + Journal::time_ago(entry.timestamp) + " <reset>")
             << " | " << entry.action;
        if (!entry.details.empty())
            cout << " - " << entry.details;
        cout << '\n';
    }

    return 0;
}

int handle_size(const AppConfig& config, const vector<string>& tokens){

    // Без аргумента показываем таблицу всех решений.
    if (tokens.size() < 2) {
        print_solution_info_table(config, list_solutions(config));
        return 0;
    }

    const std::filesystem::path root_solution = config.solutions_dir / tokens[1];
    if (!std::filesystem::is_directory(root_solution)) {
        cout << echo("<red> Solution not found: <reset> " + tokens[1]) << '\n';
        return 1;
    }

    print_solution_info_table(config, {tokens[1]});
    return 0;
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
        if (cmd == "scaffold") {
            return handle_scaffold(tokens);
        }
        if (cmd == "size") {
            return handle_size(config, tokens);
        }
        if (cmd == "journal") {
            return handle_journal(config, tokens);
        }

        cout << echo("<red>Unknown command:<reset> " + cmd) << '\n';
        return 1;
    } catch (const exception& error) {
        cout << echo(error.what()) << '\n';
        return 1;
    }
}
