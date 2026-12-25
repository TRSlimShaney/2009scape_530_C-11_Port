#include "core/DateUtil.h"

#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<jext::java_util_Calendar> DateUtil::calendar;
Array<Text> DateUtil::MONTHS = Array<Text>{"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul",
    "Aug", "Sep", "Oct", "Nov", "Dec"};
Array<Text> DateUtil::DAYS = Array<Text>{"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
Array<Text> DateUtil::SCRIPT_MONTHS = Array<Text>{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

Text DateUtil::getDateString(int64_t date) {
    calendar->setTime(makeRef<jext::java_util_Date>(date));
    int dayOfWeek = calendar->get(jext::java_util_Calendar::DAY_OF_WEEK);
    int day = calendar->get(jext::java_util_Calendar::DATE);
    int month = calendar->get(jext::java_util_Calendar::MONTH);
    int year = calendar->get(jext::java_util_Calendar::YEAR);
    int hour = calendar->get(jext::java_util_Calendar::HOUR_OF_DAY);
    int minute = calendar->get(jext::java_util_Calendar::MINUTE);
    int second = calendar->get(jext::java_util_Calendar::SECOND);
    return DAYS[dayOfWeek - 1] + ", " + Text::number(day / 10) + Text::number(day % 10) + "-" + MONTHS[month] + "-" + Text::number(year) + " " + Text::number(hour / 10) + Text::number(hour % 10) + ":" + Text::number(minute / 10) + Text::number(minute % 10) + ":" + Text::number(second / 10) + Text::number(second % 10) + " GMT";
}

void DateUtil::clinit() {
    calendar = jext::java_util_Calendar::getInstance(jext::java_util_TimeZone::getTimeZone(jvm::String("GMT")));
}

} // namespace rt4
