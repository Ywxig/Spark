#include "includes/journal.hpp"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

namespace Journal {

namespace {

constexpr const char* kTimestampFormat = "%Y-%m-%d %H:%M:%S";
constexpr const char* kSeparator = " | ";

std::string format_timestamp(std::time_t moment) {
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &moment);
#else
    localtime_r(&moment, &local);
#endif

    std::ostringstream ss;
    ss << std::put_time(&local, kTimestampFormat);
    return ss.str();
}

std::time_t parse_timestamp(const std::string& text) {
    std::tm local{};
    std::istringstream ss(text);
    ss >> std::get_time(&local, kTimestampFormat);
    if (ss.fail())
        return 0;

    local.tm_isdst = -1;
    return std::mktime(&local);
}

// Детали пишутся в одну строку, чтобы не ломать формат журнала.
std::string one_line(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    std::replace(text.begin(), text.end(), '\r', ' ');
    return text;
}

std::string plural(std::time_t count, const char* singular, const char* plural_form) {
    return std::to_string(count) + " " + (count == 1 ? singular : plural_form);
}

} // namespace

fs::path journal_path(const fs::path& solution_dir) {
    return solution_dir / "journal.log";
}

void log_action(const fs::path& solution_dir,
                const std::string& action,
                const std::string& details) {
    std::error_code ec;
    if (!fs::is_directory(solution_dir, ec))
        return;

    std::ofstream file(journal_path(solution_dir), std::ios::app);
    if (!file)
        return;

    file << format_timestamp(std::time(nullptr))
         << kSeparator << one_line(action)
         << kSeparator << one_line(details) << '\n';
}

std::vector<Entry> read_entries(const fs::path& solution_dir) {
    std::vector<Entry> entries;

    std::ifstream file(journal_path(solution_dir));
    if (!file)
        return entries;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty())
            continue;

        const std::size_t first = line.find(kSeparator);
        if (first == std::string::npos)
            continue;

        Entry entry;
        entry.timestamp = parse_timestamp(line.substr(0, first));

        const std::size_t second = line.find(kSeparator, first + 3);
        if (second == std::string::npos) {
            entry.action = line.substr(first + 3);
        } else {
            entry.action = line.substr(first + 3, second - first - 3);
            entry.details = line.substr(second + 3);
        }

        entries.push_back(std::move(entry));
    }

    return entries;
}

std::string time_ago(std::time_t moment, std::time_t now) {
    if (moment <= 0)
        return "unknown time";

    if (now <= moment)
        return "just now";

    const std::time_t seconds = now - moment;
    if (seconds < 60)
        return "just now";

    const std::time_t minutes = seconds / 60;
    if (minutes < 60)
        return plural(minutes, "min", "mins") + " ago";

    const std::time_t hours = minutes / 60;
    if (hours < 24)
        return plural(hours, "hour", "hours") + " ago";

    const std::time_t days = hours / 24;
    if (days < 30)
        return plural(days, "day", "days") + " ago";

    const std::time_t months = days / 30;
    if (months < 12)
        return plural(months, "month", "months") + " ago";

    const std::time_t years = days / 365;
    return plural(years, "year", "years") + " ago";
}

std::string time_ago(const std::string& timestamp) {
    const std::time_t moment = parse_timestamp(timestamp);
    if (moment == 0)
        return "unknown time";
    return time_ago(moment);
}

} // namespace Journal
