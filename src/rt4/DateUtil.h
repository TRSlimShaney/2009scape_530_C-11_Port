#ifndef RT4_DATEUTIL_H
#define RT4_DATEUTIL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class DateUtil : public jvm::JObject {
public:
    static Ref<jext::java_util_Calendar> calendar;  // initializer not ported
    static Ref<JagString> DEC;
    static Ref<JagString> JUL;
    static Ref<JagString> MAY;
    static Ref<JagString> NOV;
    static Ref<JagString> MAR;
    static Ref<JagString> JAN;
    static Ref<JagString> FEB;
    static Ref<JagString> APR;
    static Ref<JagString> JUN;
    static Ref<JagString> AUG;
    static Ref<JagString> SEP;
    static Ref<JagString> OCT;
    static JArray<Ref<JagString>> MONTHS;
    static Ref<JagString> SAT;
    static Ref<JagString> MON;
    static Ref<JagString> FRI;
    static Ref<JagString> SUN;
    static Ref<JagString> TUE;
    static Ref<JagString> WED;
    static Ref<JagString> THU;
    static JArray<Ref<JagString>> DAYS;
    static Ref<JagString> JAN_2;
    static Ref<JagString> FEB_2;
    static Ref<JagString> MAR_2;
    static Ref<JagString> APR_2;
    static Ref<JagString> MAY_2;
    static Ref<JagString> JUN_2;
    static Ref<JagString> JUL_2;
    static Ref<JagString> AUG_2;
    static Ref<JagString> SEP_2;
    static Ref<JagString> OCT_2;
    static Ref<JagString> NOV_2;
    static Ref<JagString> DEC_2;
    static JArray<Ref<JagString>> SCRIPT_MONTHS;

    DateUtil();
    virtual ~DateUtil();

    static Ref<JagString> getDateString(int64_t date);

    static void clinit();
};

} // namespace rt4

#endif
