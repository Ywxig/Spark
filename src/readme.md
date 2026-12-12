# Spark

**Локальный CLI-менеджер проектов и решений.** Создавайте рабочие пространства
из JSON-шаблонов, храните их в одном каталоге и открывайте в любимом редакторе
одной командой — без веб-интерфейса, сервера и ручного копирования файлов.

Spark работает поверх обычной файловой системы: шаблон описывает структуру и
содержимое проекта, а Spark разворачивает его в готовое решение.

```
JSON-шаблон → Spark → готовое решение
```

## Возможности

- создание решений из JSON-шаблонов;
- импорт существующего каталога как нового шаблона;
- единый каталог решений с описаниями;
- открытие проекта в любом редакторе или IDE через настраиваемую команду;
- интерактивный режим и настраиваемые псевдонимы команд;
- конфигурация через простой `config.json` рядом с исполняемым файлом.

## Структура проекта

```
Spark/
├── main.cpp                 # CLI: разбор команд и их выполнение
├── Makefile
├── Templates/               # JSON-шаблоны
├── src/
│   ├── core/
│   │   ├── includes/
│   │   │   ├── config.hpp       # AppConfig, executable_dir, load_app_config
│   │   │   ├── fs_utils.hpp     # файловая система и чтение JSON
│   │   │   ├── templates.hpp    # шаблоны и импорт каталога
│   │   │   └── solutions.hpp    # решения (создание, открытие, удаление)
│   │   ├── config.cpp
│   │   ├── fs_utils.cpp
│   │   ├── templates.cpp
│   │   └── solutions.cpp
│   ├── hendlers.cpp         # обработчики CLI-команд
│   ├── interactive.cpp      # интерактивный режим
│   ├── colorise.cpp         # раскраска вывода
│   ├── config.json          # конфигурация приложения
│   └── includes/
│       ├── colorise.hpp
│       ├── hendlers.hpp
│       ├── interactive.hpp
│       └── json.hpp
└── dist/                    # результат сборки
```

## Модули ядра

`solutions.cpp` разделён на независимые модули в `src/core/`:

| Модуль | Ответственность |
|---|---|
| `config` | `AppConfig`, `Config::executable_dir()`, `load_app_config()` |
| `fs_utils` | `read_json`, `read_file`, `validate_name`, `safe_path`, `list_entries`, `read_description` |
| `templates` | `list_templates`, `template_description`, `import_dir_as_template` |
| `solutions` | `list_solutions`, `solution_description`, `create_solution`, `open_solution`, `delete_solution` |

Заголовки модулей находятся в `src/core/includes/`. Общие заголовки
(`colorise.hpp`, `hendlers.hpp`, `interactive.hpp`, `json_extern.hpp`) остаются
в `src/includes/`.

Слой ядра не зависит от CLI: команды разбираются в `src/hendlers.cpp`,
интерактивный режим реализован в `src/interactive.cpp`, а `main.cpp` только
запускает нужный режим.

## Конфигурация

`config.json` лежит рядом с исполняемым файлом (в `dist/` после сборки):

```json
{
    "SOLUTION_DIR": "/path/to/Solutions",
    "CODE_TEMPLATE_DIR": "/path/to/Templates",
    "OPEN_IN_IDE_CMD": "dev.zed.Zed"
}
```

| Поле | Назначение |
|---|---|
| `SOLUTION_DIR` | Каталог, в котором создаются решения |
| `CODE_TEMPLATE_DIR` | Каталог с JSON-шаблонами |
| `OPEN_IN_IDE_CMD` | Команда открытия решения в редакторе |

## Шаблон

```json
{
    "name": "C++ Basic",
    "description": "Minimal C++ project",

    "CONFIGURATION": {
        "language": "cpp",
        "version": "1.0",
        "author": ""
    },

    "TREE": {
        "main.cpp": {},
        "include": {
            "utils.hpp": {}
        },
        "src": {
            "utils.cpp": {}
        }
    },

    "FILES": [
        {
            "name": "main.cpp",
            "ctx": "#include <iostream>\n\nint main() {\n    return 0;\n}"
        }
    ],

    "TMPL_COMPONENT": [
        {
            "name": "components/function.tpl",
            "ctx": "// :description\n:return_type :name(:params)\n{\n    :body\n}\n"
        }
    ]
}
```

- `TREE` создаёт структуру. Объект — каталог, пустой объект `{}` — файл.
- `FILES` заполняет файлы содержимым. Путь указывается относительно `_src_`.
- `TMPL_COMPONENT` создаёт файлы компонентов в корне решения — рядом с `_src_`,
  а не внутри него. Обычно это шаблоны для команды `scaffold`, в которых
  используются плейсхолдеры вида `:name`.
- Все секции, кроме `TREE`, `FILES` и `TMPL_COMPONENT`, попадают в
  `config.json` решения.

## Использование

```bash
make            # собрать проект
./dist/main     # показать справку
```

| Команда | Действие |
|---|---|
| `./dist/main open <name>` | Открыть решение в IDE |
| `./dist/main list` | Показать решения |
| `./dist/main list template` | Показать шаблоны |
| `./dist/main create <name> <template>` | Создать решение |
| `./dist/main delete <name>` | Удалить решение |
| `./dist/main import <dir>` | Импортировать каталог как JSON-шаблон |
| `./dist/main scaffold <generator> <destination> [key=value ...]` | Сгенерировать файл из шаблона компонента |

Псевдонимы команд задаются в `config.json` в секции `aliases`, например
`ls` → `list`, `del`/`rm` → `delete`.

Пример:

```bash
./dist/main create MyProject cpp_basic.json
```

Результат:

```
Solutions/
└── MyProject/
    ├── config.json
    ├── components/
    │   └── function.tpl
    └── _src_/
        ├── main.cpp
        ├── include/
        │   └── utils.hpp
        └── src/
            └── utils.cpp
```

После создания решения компоненты можно использовать так:

```bash
./dist/main scaffold components/function.tpl _src_/utils.cpp \
    :name=greet :return_type=void :params= :description=Greets_user :body=
```

## API

Код построен в процедурном стиле: состояние передаётся через `AppConfig`, а действия выполняют свободные функции.

```cpp
struct AppConfig {
    std::filesystem::path solutions_dir;
    std::filesystem::path templates_dir;
    std::string open_cmd;
    nlohmann::json raw_json; // весь config.json (для необязательных секций)
};

AppConfig load_app_config();

std::vector<std::string> list_solutions(const AppConfig& config);
std::vector<std::string> list_templates(const AppConfig& config);

std::string solution_description(const AppConfig& config, const std::string& name);
std::string template_description(const AppConfig& config, const std::string& name);

void create_solution(const AppConfig& config, const std::string& name, const std::string& template_name);
void open_solution(const AppConfig& config, const std::string& name);
void delete_solution(const AppConfig& config, const std::string& name);

std::string read_file(const std::filesystem::path& path);
nlohmann::json read_json(const std::filesystem::path& path, const char* not_found_error, const char* parse_error);
void import_dir_as_template(const AppConfig& config, const std::filesystem::path& dir);
```

`read_file`, `read_json`, `validate_name`, `safe_path`, `list_entries` и
`read_description` объявлены в `fs_utils.hpp` и доступны в пространстве имён
`Config`.

## Ошибки

| Код | Причина |
|---|---|
| `CONFIG_NOT_FOUND` | Не найден `config.json` рядом с исполняемым файлом |
| `CONFIG_PARSE_ERROR` | Ошибка разбора `config.json` |
| `CONFIG_IS_EMPTY` | Пустой `config.json` |
| `CONFIG_MISSING_SOLUTION_DIR` | Нет поля `SOLUTION_DIR` |
| `CONFIG_MISSING_CODE_TEMPLATE_DIR` | Нет поля `CODE_TEMPLATE_DIR` |
| `ERROR_NAME_IS_NOT_CORRECT` | Имя решения содержит путь или пустое |
| `ERROR_TEMPLATE_NOT_FOUND` | Шаблон не найден |
| `ERROR_TEMPLATE_PARSE_ERROR` | Ошибка разбора шаблона |
| `ERROR_SOLUTION_ALREADY_EXISTS` | Решение уже существует |
| `ERROR_FILE_NOT_IN_TREE` | Файл из `FILES` отсутствует в `TREE` |
| `ERROR_PATH_IS_NOT_CORRECT` | Путь выходит за пределы `_src_` |
