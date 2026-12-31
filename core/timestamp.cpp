#include "timestamp.h"

#include <array>

namespace {
int Decimal(std::string_view digits) {
    int value = 0;
    for (char digit : digits) {
        if (digit < '0' || digit > '9') {
            return -1;
        }
        value = value * 10 + digit - '0';
    }
    return value;
}

int DaysBeforeYear(int year) {
    const int years = year - 1;
    return years * 365 + years / 4 - years / 100 + years / 400;
}

std::optional<std::int64_t> Timestamp(int year, int month, int day, std::string_view clock) {
    static constexpr int days_before_month[] = {0, 31, 59, 90, 120, 151, 181,
                                               212, 243, 273, 304, 334, 365};
    if (year < 1 || month < 1 || month > 12 || day < 1 ||
        clock[2] != ':' || clock[5] != ':') {
        return std::nullopt;
    }

    const int hour = Decimal(clock.substr(0, 2));
    const int minute = Decimal(clock.substr(3, 2));
    const int second = Decimal(clock.substr(6, 2));
    const bool leap = DaysBeforeYear(year + 1) - DaysBeforeYear(year) == 366;
    const int days_in_month = days_before_month[month] - days_before_month[month - 1];
    if (day > days_in_month + (leap && month == 2) ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) {
        return std::nullopt;
    }

    const std::int64_t days = DaysBeforeYear(year) - DaysBeforeYear(1970) +
                              days_before_month[month - 1] + day - 1 + (leap && month > 2);
    return days * 86400 + hour * 3600 + minute * 60 + second;
}
}

std::optional<std::int64_t> ParseLogTimestamp(std::string_view time) {
    const auto day_end = time.find('/');
    if (day_end != 1 && day_end != 2) {
        return std::nullopt;
    }

    const int day = Decimal(time.substr(0, day_end));
    time.remove_prefix(day_end + 1);
    if (time.size() != 23 || time[3] != '/' || time[8] != ':' ||
        time[17] != ' ' || (time[18] != '+' && time[18] != '-')) {
        return std::nullopt;
    }

    static constexpr std::array<std::string_view, 12> months = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    int month = 1;
    while (month <= 12 && months[month - 1] != time.substr(0, 3)) {
        ++month;
    }

    auto timestamp = Timestamp(Decimal(time.substr(4, 4)), month, day, time.substr(9, 8));
    const int offset_hour = Decimal(time.substr(19, 2));
    const int offset_minute = Decimal(time.substr(21, 2));
    if (!timestamp || offset_hour < 0 || offset_hour > 23 ||
        offset_minute < 0 || offset_minute > 59) {
        return std::nullopt;
    }

    const int offset = offset_hour * 3600 + offset_minute * 60;
    return *timestamp + (time[18] == '-' ? offset : -offset);
}

std::optional<std::int64_t> ParseUtcTimestamp(std::string_view time) {
    if (time.size() != 20 || time[4] != '-' || time[7] != '-' ||
        time[10] != 'T' || time[19] != 'Z') {
        return std::nullopt;
    }
    return Timestamp(Decimal(time.substr(0, 4)), Decimal(time.substr(5, 2)),
                     Decimal(time.substr(8, 2)), time.substr(11, 8));
}
