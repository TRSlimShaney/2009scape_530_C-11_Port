#ifndef RT4_LANGUTILS_H
#define RT4_LANGUTILS_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class LangUtils {
public:
    static JArray<Text> LANGUAGES;

    static int getLanguageId(Text language);

    static void clinit();
};

} // namespace rt4

#endif
