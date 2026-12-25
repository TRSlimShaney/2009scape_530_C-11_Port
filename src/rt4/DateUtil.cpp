#include "rt4/DateUtil.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<jext::java_util_Calendar> DateUtil::calendar;
Ref<JagString> DateUtil::DEC;
Ref<JagString> DateUtil::JUL;
Ref<JagString> DateUtil::MAY;
Ref<JagString> DateUtil::NOV;
Ref<JagString> DateUtil::MAR;
Ref<JagString> DateUtil::JAN;
Ref<JagString> DateUtil::FEB;
Ref<JagString> DateUtil::APR;
Ref<JagString> DateUtil::JUN;
Ref<JagString> DateUtil::AUG;
Ref<JagString> DateUtil::SEP;
Ref<JagString> DateUtil::OCT;
JArray<Ref<JagString>> DateUtil::MONTHS;
Ref<JagString> DateUtil::SAT;
Ref<JagString> DateUtil::MON;
Ref<JagString> DateUtil::FRI;
Ref<JagString> DateUtil::SUN;
Ref<JagString> DateUtil::TUE;
Ref<JagString> DateUtil::WED;
Ref<JagString> DateUtil::THU;
JArray<Ref<JagString>> DateUtil::DAYS;
Ref<JagString> DateUtil::JAN_2;
Ref<JagString> DateUtil::FEB_2;
Ref<JagString> DateUtil::MAR_2;
Ref<JagString> DateUtil::APR_2;
Ref<JagString> DateUtil::MAY_2;
Ref<JagString> DateUtil::JUN_2;
Ref<JagString> DateUtil::JUL_2;
Ref<JagString> DateUtil::AUG_2;
Ref<JagString> DateUtil::SEP_2;
Ref<JagString> DateUtil::OCT_2;
Ref<JagString> DateUtil::NOV_2;
Ref<JagString> DateUtil::DEC_2;
JArray<Ref<JagString>> DateUtil::SCRIPT_MONTHS;

DateUtil::DateUtil() {
}

DateUtil::~DateUtil() {
}

Ref<JagString> DateUtil::getDateString(int64_t date) {
    calendar->setTime(jnew<jext::java_util_Date>(date));
    int dayOfWeek = calendar->get(jext::java_util_Calendar::DAY_OF_WEEK);
    int day = calendar->get(jext::java_util_Calendar::DATE);
    int month = calendar->get(jext::java_util_Calendar::MONTH);
    int year = calendar->get(jext::java_util_Calendar::YEAR);
    int hour = calendar->get(jext::java_util_Calendar::HOUR_OF_DAY);
    int minute = calendar->get(jext::java_util_Calendar::MINUTE);
    int second = calendar->get(jext::java_util_Calendar::SECOND);
    return JagString::concatenate(JArray<Ref<JagString>>{DAYS[dayOfWeek - 1], JagString::COMMA_SPACE, JagString::parseInt(day / 10), JagString::parseInt(day % 10), JagString::HYPHEN, MONTHS[month], JagString::HYPHEN, JagString::parseInt(year), JagString::SPACE, JagString::parseInt(hour / 10), JagString::parseInt(hour % 10), JagString::COLON, JagString::parseInt(minute / 10), JagString::parseInt(minute % 10), JagString::COLON, JagString::parseInt(second / 10), JagString::parseInt(second % 10), JagString::TIMEZONE});
}

// static initializers, in Java's textual order
void DateUtil::clinit() {
    calendar = jext::java_util_Calendar::getInstance(jext::java_util_TimeZone::getTimeZone(jvm::String("GMT")));
    DEC = JagString::parse(jvm::String("Dec"));
    JUL = JagString::parse(jvm::String("Jul"));
    MAY = JagString::parse(jvm::String("May"));
    NOV = JagString::parse(jvm::String("Nov"));
    MAR = JagString::parse(jvm::String("Mar"));
    JAN = JagString::parse(jvm::String("Jan"));
    FEB = JagString::parse(jvm::String("Feb"));
    APR = JagString::parse(jvm::String("Apr"));
    JUN = JagString::parse(jvm::String("Jun"));
    AUG = JagString::parse(jvm::String("Aug"));
    SEP = JagString::parse(jvm::String("Sep"));
    OCT = JagString::parse(jvm::String("Oct"));
    MONTHS = JArray<Ref<JagString>>{DateUtil::JAN, DateUtil::FEB, DateUtil::MAR, DateUtil::APR, DateUtil::MAY, DateUtil::JUN, DateUtil::JUL,
        DateUtil::AUG, DateUtil::SEP, DateUtil::OCT, DateUtil::NOV, DateUtil::DEC};
    SAT = JagString::parse(jvm::String("Sat"));
    MON = JagString::parse(jvm::String("Mon"));
    FRI = JagString::parse(jvm::String("Fri"));
    SUN = JagString::parse(jvm::String("Sun"));
    TUE = JagString::parse(jvm::String("Tue"));
    WED = JagString::parse(jvm::String("Wed"));
    THU = JagString::parse(jvm::String("Thu"));
    DAYS = JArray<Ref<JagString>>{DateUtil::SUN, DateUtil::MON, DateUtil::TUE, DateUtil::WED, DateUtil::THU, DateUtil::FRI, DateUtil::SAT};
    JAN_2 = JagString::parse(jvm::String("Jan"));
    FEB_2 = JagString::parse(jvm::String("Feb"));
    MAR_2 = JagString::parse(jvm::String("Mar"));
    APR_2 = JagString::parse(jvm::String("Apr"));
    MAY_2 = JagString::parse(jvm::String("May"));
    JUN_2 = JagString::parse(jvm::String("Jun"));
    JUL_2 = JagString::parse(jvm::String("Jul"));
    AUG_2 = JagString::parse(jvm::String("Aug"));
    SEP_2 = JagString::parse(jvm::String("Sep"));
    OCT_2 = JagString::parse(jvm::String("Oct"));
    NOV_2 = JagString::parse(jvm::String("Nov"));
    DEC_2 = JagString::parse(jvm::String("Dec"));
    SCRIPT_MONTHS = JArray<Ref<JagString>>{DateUtil::JAN_2, DateUtil::FEB_2, DateUtil::MAR_2, DateUtil::APR_2, DateUtil::MAY_2, DateUtil::JUN_2,
        DateUtil::JUL_2, DateUtil::AUG_2, DateUtil::SEP_2, DateUtil::OCT_2, DateUtil::NOV_2, DateUtil::DEC_2};
}

} // namespace rt4
