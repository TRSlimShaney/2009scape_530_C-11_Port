#ifndef RT4_DATEUTIL_H
#define RT4_DATEUTIL_H

#include <cstdint>

namespace rt4 {

// Dates in the player's own time zone.
struct LocalDate {
    int year;
    int month;  // from 1
    int day;
    int hour;
    int minute;
    int second;

    static LocalDate at(int64_t millis);  // since 1970
    static LocalDate now();
};

// The game counts days from its launch, 27 February 2002.
namespace gamedays {

int at(int64_t millis);  // since 1970
int64_t toMillis(int day);
int of(int year, int month, int day);  // a month past the end of the year is in the next

} // namespace gamedays

} // namespace rt4

#endif
