#include <ctime>
#include "includes/data.hpp"

Data data() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif

    Data current{};
    current.day = static_cast<uint8_t>(local.tm_mday);
    current.month = static_cast<uint8_t>(local.tm_mon + 1);
    current.year = local.tm_year + 1900;
    current.hour = static_cast<uint8_t>(local.tm_hour);
    current.minute = static_cast<uint8_t>(local.tm_min);
    current.second = static_cast<uint8_t>(local.tm_sec);

    return current;
}

TimePoint time_now() {
    return std::chrono::steady_clock::now();
}

double time_diff(const TimePoint& start, const TimePoint& end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}
