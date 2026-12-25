#ifndef RT4_DATEUTIL_H
#define RT4_DATEUTIL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class DateUtil : public jvm::JObject {
public:
    static jvm::Ref<jext::java_util_Calendar> calendar;  // initializer not ported
    static jvm::Ref<JagString> DEC;
    static jvm::Ref<JagString> JUL;
    static jvm::Ref<JagString> MAY;
    static jvm::Ref<JagString> NOV;
    static jvm::Ref<JagString> MAR;
    static jvm::Ref<JagString> JAN;
    static jvm::Ref<JagString> FEB;
    static jvm::Ref<JagString> APR;
    static jvm::Ref<JagString> JUN;
    static jvm::Ref<JagString> AUG;
    static jvm::Ref<JagString> SEP;
    static jvm::Ref<JagString> OCT;
    static jvm::JArray<jvm::Ref<JagString> > MONTHS;
    static jvm::Ref<JagString> SAT;
    static jvm::Ref<JagString> MON;
    static jvm::Ref<JagString> FRI;
    static jvm::Ref<JagString> SUN;
    static jvm::Ref<JagString> TUE;
    static jvm::Ref<JagString> WED;
    static jvm::Ref<JagString> THU;
    static jvm::JArray<jvm::Ref<JagString> > DAYS;
    static jvm::Ref<JagString> JAN_2;
    static jvm::Ref<JagString> FEB_2;
    static jvm::Ref<JagString> MAR_2;
    static jvm::Ref<JagString> APR_2;
    static jvm::Ref<JagString> MAY_2;
    static jvm::Ref<JagString> JUN_2;
    static jvm::Ref<JagString> JUL_2;
    static jvm::Ref<JagString> AUG_2;
    static jvm::Ref<JagString> SEP_2;
    static jvm::Ref<JagString> OCT_2;
    static jvm::Ref<JagString> NOV_2;
    static jvm::Ref<JagString> DEC_2;
    static jvm::JArray<jvm::Ref<JagString> > SCRIPT_MONTHS;

    DateUtil();
    virtual ~DateUtil();

    static jvm::Ref<JagString> getDateString(int64_t date);

    static void clinit();
};

} // namespace rt4

#endif
