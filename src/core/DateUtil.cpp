#include "core/DateUtil.h"

#include "core/JagString.h"
#include "jvm/JavaExternals.h"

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

void DateUtil::clinit() {
    calendar = jext::java_util_Calendar::getInstance(jext::java_util_TimeZone::getTimeZone(jvm::String("GMT")));
    DEC = JagString::text("Dec");
    JUL = JagString::text("Jul");
    MAY = JagString::text("May");
    NOV = JagString::text("Nov");
    MAR = JagString::text("Mar");
    JAN = JagString::text("Jan");
    FEB = JagString::text("Feb");
    APR = JagString::text("Apr");
    JUN = JagString::text("Jun");
    AUG = JagString::text("Aug");
    SEP = JagString::text("Sep");
    OCT = JagString::text("Oct");
    MONTHS = JArray<Ref<JagString>>{DateUtil::JAN, DateUtil::FEB, DateUtil::MAR, DateUtil::APR, DateUtil::MAY, DateUtil::JUN, DateUtil::JUL,
        DateUtil::AUG, DateUtil::SEP, DateUtil::OCT, DateUtil::NOV, DateUtil::DEC};
    SAT = JagString::text("Sat");
    MON = JagString::text("Mon");
    FRI = JagString::text("Fri");
    SUN = JagString::text("Sun");
    TUE = JagString::text("Tue");
    WED = JagString::text("Wed");
    THU = JagString::text("Thu");
    DAYS = JArray<Ref<JagString>>{DateUtil::SUN, DateUtil::MON, DateUtil::TUE, DateUtil::WED, DateUtil::THU, DateUtil::FRI, DateUtil::SAT};
    JAN_2 = JagString::text("Jan");
    FEB_2 = JagString::text("Feb");
    MAR_2 = JagString::text("Mar");
    APR_2 = JagString::text("Apr");
    MAY_2 = JagString::text("May");
    JUN_2 = JagString::text("Jun");
    JUL_2 = JagString::text("Jul");
    AUG_2 = JagString::text("Aug");
    SEP_2 = JagString::text("Sep");
    OCT_2 = JagString::text("Oct");
    NOV_2 = JagString::text("Nov");
    DEC_2 = JagString::text("Dec");
    SCRIPT_MONTHS = JArray<Ref<JagString>>{DateUtil::JAN_2, DateUtil::FEB_2, DateUtil::MAR_2, DateUtil::APR_2, DateUtil::MAY_2, DateUtil::JUN_2,
        DateUtil::JUL_2, DateUtil::AUG_2, DateUtil::SEP_2, DateUtil::OCT_2, DateUtil::NOV_2, DateUtil::DEC_2};
}

} // namespace rt4
