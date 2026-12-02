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
    RT4_NOT_PORTED("DateUtil.getDateString(long)");
    /* Java:
    {
        calendar.setTime(new Date(date));
        int dayOfWeek = calendar.get(Calendar.DAY_OF_WEEK);
        int day = calendar.get(Calendar.DATE);
        int month = calendar.get(Calendar.MONTH);
        int year = calendar.get(Calendar.YEAR);
        int hour = calendar.get(Calendar.HOUR_OF_DAY);
        int minute = calendar.get(Calendar.MINUTE);
        int second = calendar.get(Calendar.SECOND);
        return JagString.concatenate(new JagString[]{DAYS[dayOfWeek - 1], JagString.COMMA_SPACE, JagString.parseInt(day / 10), JagString.parseInt(day % 10), JagString.HYPHEN, MONTHS[month], JagString.HYPHEN, JagString.parseInt(year), JagString.SPACE, JagString.parseInt(hour / 10), JagString.parseInt(hour % 10), JagString.COLON, JagString.parseInt(minute / 10), JagString.parseInt(minute % 10), JagString.COLON, JagString.parseInt(second / 10), JagString.parseInt(second % 10), JagString.TIMEZONE});
    }
    */
}

// static initializers, in Java's textual order
void DateUtil::clinit() {
    RT4_NOT_PORTED("DateUtil.<clinit>");
    /* Java (remaining static initializers):
    calendar = Calendar.getInstance(TimeZone.getTimeZone("GMT"));
    DEC = JagString.parse("Dec");
    JUL = JagString.parse("Jul");
    MAY = JagString.parse("May");
    NOV = JagString.parse("Nov");
    MAR = JagString.parse("Mar");
    JAN = JagString.parse("Jan");
    FEB = JagString.parse("Feb");
    APR = JagString.parse("Apr");
    JUN = JagString.parse("Jun");
    AUG = JagString.parse("Aug");
    SEP = JagString.parse("Sep");
    OCT = JagString.parse("Oct");
    MONTHS = new JagString[]{JAN, FEB, MAR, APR, MAY, JUN, JUL, AUG, SEP, OCT, NOV, DEC};
    SAT = JagString.parse("Sat");
    MON = JagString.parse("Mon");
    FRI = JagString.parse("Fri");
    SUN = JagString.parse("Sun");
    TUE = JagString.parse("Tue");
    WED = JagString.parse("Wed");
    THU = JagString.parse("Thu");
    DAYS = new JagString[]{SUN, MON, TUE, WED, THU, FRI, SAT};
    JAN_2 = JagString.parse("Jan");
    FEB_2 = JagString.parse("Feb");
    MAR_2 = JagString.parse("Mar");
    APR_2 = JagString.parse("Apr");
    MAY_2 = JagString.parse("May");
    JUN_2 = JagString.parse("Jun");
    JUL_2 = JagString.parse("Jul");
    AUG_2 = JagString.parse("Aug");
    SEP_2 = JagString.parse("Sep");
    OCT_2 = JagString.parse("Oct");
    NOV_2 = JagString.parse("Nov");
    DEC_2 = JagString.parse("Dec");
    SCRIPT_MONTHS = new JagString[]{JAN_2, FEB_2, MAR_2, APR_2, MAY_2, JUN_2, JUL_2, AUG_2, SEP_2, OCT_2, NOV_2, DEC_2};
    */
}


} // namespace rt4
