#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "includes/colorise.hpp"
#include "includes/print.hpp"
#include "core/includes/fs_utils.hpp"
#include "core/includes/solutions.hpp"

using namespace std;

template <size_t ColsCount>
class Table {
public:
    using Row = array<string, ColsCount>;
    using Head = array<string, ColsCount>;

    Table(uint8_t width, uint8_t height, const Head& head)
        : width_(width), height_(height), head_(head) {}

    // Добавляет строку. Лишние значения отбрасываются,
    // недостающие остаются пустыми строками.
    void addRow(const vector<string>& data) {
        Row row{};
        const size_t count = min(data.size(), ColsCount);

        for (size_t i = 0; i < count; ++i) {
            row[i] = data[i];
        }

        rows_.push_back(row);
    }

    void render() const {
        const auto widths = columnWidths();

        printSeparator(widths);
        printRowHead(head_, widths);
        printSeparator(widths);
        for (const auto& row : rows_) {
            printRow(row, widths);
        }
        printSeparator(widths);
    }

private:
    using Widths = array<size_t, ColsCount>;

    // Длина в символах, а не в байтах (кириллица в UTF-8 = 2 байта на букву):
    // считаем только байты, которые не являются "продолжением" символа.
    static size_t displayLength(const string& s) {
        size_t len = 0;
        for (unsigned char c : s) {
            if ((c & 0xC0) != 0x80) ++len;
        }
        return len;
    }

    // Ширина колонки = самая длинная ячейка (шапка + все строки).
    Widths columnWidths() const {
        Widths widths{};
        for (size_t i = 0; i < ColsCount; ++i) {
            widths[i] = displayLength(head_[i]);
        }
        for (const auto& row : rows_) {
            for (size_t i = 0; i < ColsCount; ++i) {
                widths[i] = max(widths[i], displayLength(row[i]));
            }
        }
        return widths;
    }

    // +-------+-----+
    void printSeparator(const Widths& widths) const {
        cout << '+';
        for (size_t w : widths) {
            cout << string(w + 2, '-') << '+';
        }
        cout << '\n';
    }

    // | имя   | возраст  |
    void printRowHead(const Row& row, const Widths& widths) const {
        cout << '|';
        for (size_t i = 0; i < ColsCount; ++i) {
            const size_t padding = widths[i] - displayLength(row[i]);
            cout << ' ' << echo("<yellow>" + row[i] + string(padding, ' ')) << " |";
        }
        cout << '\n';
    }

    // | Аня   | 20  |
    void printRow(const Row& row, const Widths& widths) const {
        cout << '|';
        for (size_t i = 0; i < ColsCount; ++i) {
            const size_t padding = widths[i] - displayLength(row[i]);
            cout << ' ' << row[i] << string(padding, ' ') << " |";
        }
        cout << '\n';
    }

    uint8_t width_  = 0;   // Ширина окна терминала
    uint8_t height_ = 0;   // Высота окна терминала

    Head head_;            // Шапка таблицы

    vector<Row> rows_;
};

void print_sizes_table(const AppConfig& config, const vector<string>& names) {
    Table<2> table(0, 0, {"Dir", "Size"});

    std::uintmax_t total = 0;
    for (const string& name : names) {
        const std::uintmax_t size = count_dir_size(config.solutions_dir / name);
        total += size;
        table.addRow({name, format_size(size)});
    }

    // Итоговую строку показываем только когда директорий несколько.
    if (names.size() > 1) {
        table.addRow({"Всего", format_size(total)});
    }

    table.render();
}
