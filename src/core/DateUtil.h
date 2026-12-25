#ifndef RT4_DATEUTIL_H
#define RT4_DATEUTIL_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class DateUtil {
public:
    static Ref<jext::java_util_Calendar> calendar;  // initializer not ported
    static JArray<Text> MONTHS;
    static JArray<Text> DAYS;
    static JArray<Text> SCRIPT_MONTHS;

    static Text getDateString(int64_t date);

    static void clinit();
};

} // namespace rt4

#endif
