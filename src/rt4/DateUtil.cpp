// rt4/DateUtil.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/DateUtil.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- DateUtil --------------------------------------------------------------

jvm::Ref<jext::java_util_Calendar> DateUtil::calendar;
jvm::Ref<JagString> DateUtil::DEC;
jvm::Ref<JagString> DateUtil::JUL;
jvm::Ref<JagString> DateUtil::MAY;
jvm::Ref<JagString> DateUtil::NOV;
jvm::Ref<JagString> DateUtil::MAR;
jvm::Ref<JagString> DateUtil::JAN;
jvm::Ref<JagString> DateUtil::FEB;
jvm::Ref<JagString> DateUtil::APR;
jvm::Ref<JagString> DateUtil::JUN;
jvm::Ref<JagString> DateUtil::AUG;
jvm::Ref<JagString> DateUtil::SEP;
jvm::Ref<JagString> DateUtil::OCT;
jvm::JArray<jvm::Ref<JagString> > DateUtil::MONTHS;
jvm::Ref<JagString> DateUtil::SAT;
jvm::Ref<JagString> DateUtil::MON;
jvm::Ref<JagString> DateUtil::FRI;
jvm::Ref<JagString> DateUtil::SUN;
jvm::Ref<JagString> DateUtil::TUE;
jvm::Ref<JagString> DateUtil::WED;
jvm::Ref<JagString> DateUtil::THU;
jvm::JArray<jvm::Ref<JagString> > DateUtil::DAYS;
jvm::Ref<JagString> DateUtil::JAN_2;
jvm::Ref<JagString> DateUtil::FEB_2;
jvm::Ref<JagString> DateUtil::MAR_2;
jvm::Ref<JagString> DateUtil::APR_2;
jvm::Ref<JagString> DateUtil::MAY_2;
jvm::Ref<JagString> DateUtil::JUN_2;
jvm::Ref<JagString> DateUtil::JUL_2;
jvm::Ref<JagString> DateUtil::AUG_2;
jvm::Ref<JagString> DateUtil::SEP_2;
jvm::Ref<JagString> DateUtil::OCT_2;
jvm::Ref<JagString> DateUtil::NOV_2;
jvm::Ref<JagString> DateUtil::DEC_2;
jvm::JArray<jvm::Ref<JagString> > DateUtil::SCRIPT_MONTHS;

DateUtil::DateUtil() {
}

DateUtil::~DateUtil() {
}

// client!cj.a (JB)Lclient!na;
jvm::Ref<JagString> DateUtil::getDateString(jlong date) {
    DateUtil::calendar->setTime(jvm::jnew<jext::java_util_Date>(date));
    jint dayOfWeek = DateUtil::calendar->get(jext::java_util_Calendar::DAY_OF_WEEK);
    jint day = DateUtil::calendar->get(jext::java_util_Calendar::DATE);
    jint month = DateUtil::calendar->get(jext::java_util_Calendar::MONTH);
    jint year = DateUtil::calendar->get(jext::java_util_Calendar::YEAR);
    jint hour = DateUtil::calendar->get(jext::java_util_Calendar::HOUR_OF_DAY);
    jint minute = DateUtil::calendar->get(jext::java_util_Calendar::MINUTE);
    jint second = DateUtil::calendar->get(jext::java_util_Calendar::SECOND);
    return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{DateUtil::DAYS[dayOfWeek - 1], JagString::COMMA_SPACE, JagString::parseInt(day / 10), JagString::parseInt(day % 10), JagString::HYPHEN, DateUtil::MONTHS[month], JagString::HYPHEN, JagString::parseInt(year), JagString::SPACE, JagString::parseInt(hour / 10), JagString::parseInt(hour % 10), JagString::COLON, JagString::parseInt(minute / 10), JagString::parseInt(minute % 10), JagString::COLON, JagString::parseInt(second / 10), JagString::parseInt(second % 10), JagString::TIMEZONE});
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
    MONTHS = jvm::JArray<jvm::Ref<JagString> >{DateUtil::JAN, DateUtil::FEB, DateUtil::MAR, DateUtil::APR, DateUtil::MAY, DateUtil::JUN, DateUtil::JUL,
        DateUtil::AUG, DateUtil::SEP, DateUtil::OCT, DateUtil::NOV, DateUtil::DEC};
    SAT = JagString::parse(jvm::String("Sat"));
    MON = JagString::parse(jvm::String("Mon"));
    FRI = JagString::parse(jvm::String("Fri"));
    SUN = JagString::parse(jvm::String("Sun"));
    TUE = JagString::parse(jvm::String("Tue"));
    WED = JagString::parse(jvm::String("Wed"));
    THU = JagString::parse(jvm::String("Thu"));
    DAYS = jvm::JArray<jvm::Ref<JagString> >{DateUtil::SUN, DateUtil::MON, DateUtil::TUE, DateUtil::WED, DateUtil::THU, DateUtil::FRI, DateUtil::SAT};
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
    SCRIPT_MONTHS = jvm::JArray<jvm::Ref<JagString> >{DateUtil::JAN_2, DateUtil::FEB_2, DateUtil::MAR_2, DateUtil::APR_2, DateUtil::MAY_2, DateUtil::JUN_2,
        DateUtil::JUL_2, DateUtil::AUG_2, DateUtil::SEP_2, DateUtil::OCT_2, DateUtil::NOV_2, DateUtil::DEC_2};
}


} // namespace rt4
