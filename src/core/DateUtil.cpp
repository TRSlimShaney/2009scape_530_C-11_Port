#include "core/DateUtil.h"

#include <chrono>
#include <ctime>

namespace rt4 {

namespace {

const int64_t DAY = 86400000;
const int LAUNCH = 11745;  // days after 1970 began

int64_t floorDivide(int64_t a, int64_t b) { return a / b - (a % b != 0 && (a < 0) != (b < 0) ? 1 : 0); }

// The days from 1 January 1970 to a date of the Gregorian calendar.
int64_t daysTo(int64_t year, int month, int64_t day) {
    // count years from March, so that a leap day comes last
    if (month <= 2) year--;
    const int64_t era = floorDivide(year, 400);
    const int64_t yearOfEra = year - era * 400;
    const int64_t dayOfYear = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
    return era * 146097 + yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear - 719468;
}

bool toLocal(int64_t millis, std::tm& local) {
    const std::time_t time = (std::time_t)floorDivide(millis, 1000);
#if defined(_WIN32)
    return localtime_s(&local, &time) == 0;
#else
    return localtime_r(&time, &local) != nullptr;
#endif
}

// How far the player's time is ahead of UTC then.
int64_t offsetAt(int64_t millis) {
    std::tm local;
    if (!toLocal(millis, local)) return 0;
    const int64_t days = daysTo(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
    return ((days * 24 + local.tm_hour) * 3600 + local.tm_min * 60 + local.tm_sec - floorDivide(millis, 1000)) * 1000;
}

} // namespace

LocalDate LocalDate::at(int64_t millis) {
    std::tm local = {};
    if (!toLocal(millis, local)) {
        // what Windows has no local time for, before 1970
        const int64_t days = floorDivide(millis, DAY);
        LocalDate date = {1970, 1, 1, 0, 0, 0};
        while (daysTo(date.year, 1, 1) > days) date.year--;
        while (daysTo(date.year + 1, 1, 1) <= days) date.year++;
        while (date.month < 12 && daysTo(date.year, date.month + 1, 1) <= days) date.month++;
        date.day = (int)(days - daysTo(date.year, date.month, 1)) + 1;
        const int seconds = (int)((millis - days * DAY) / 1000);
        date.hour = seconds / 3600;
        date.minute = seconds / 60 % 60;
        date.second = seconds % 60;
        return date;
    }
    return LocalDate{local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec};
}

LocalDate LocalDate::now() {
    using namespace std::chrono;
    return at(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

int gamedays::at(int64_t millis) { return (int)(millis / DAY) - LAUNCH; }

int64_t gamedays::toMillis(int day) { return ((int64_t)day + LAUNCH) * DAY; }

int gamedays::of(int year, int month, int day) {
    const int64_t years = floorDivide(month - 1, 12);
    const int64_t noon = daysTo(year + years, (int)(month - years * 12), 1) * DAY + (day - 1) * DAY + DAY / 2;
    return at(noon - offsetAt(noon - offsetAt(noon)));
}

} // namespace rt4
