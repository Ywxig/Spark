#pragma once

#include <chrono>
#include <cstdint>
#include <iostream>
#include <type_traits>
#include <utility>

struct Data {
    uint8_t day;    // 1..31
    uint8_t month;  // 1..12
    int year;       // полный год
    uint8_t hour;   // 0..23
    uint8_t minute; // 0..59
    uint8_t second; // 0..60
};

Data data();

using TimePoint = std::chrono::steady_clock::time_point;

// Текущий момент и разность между замерами (в миллисекундах).
TimePoint time_now();
double time_diff(const TimePoint& start, const TimePoint& end);

// "Декоратор": вызывает func, замеряет время выполнения,
// печатает его и возвращает результат func.
template <typename Func>
auto timer(Func&& func) {
    using Result = std::invoke_result_t<Func>;

    TimePoint start = time_now();

    if constexpr (std::is_void_v<Result>) {
        std::forward<Func>(func)();
        TimePoint end = time_now();
        std::cout << "Elapsed: " << time_diff(start, end) << " ms\n";
    } else {
        Result result = std::forward<Func>(func)();
        TimePoint end = time_now();
        std::cout << "Elapsed: " << time_diff(start, end) << " ms\n";
        return result;
    }
}
