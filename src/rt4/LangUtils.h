#ifndef RT4_LANGUTILS_H
#define RT4_LANGUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class LangUtils : public jvm::JObject {
public:
    static Ref<JagString> LANG_PT;
    static Ref<JagString> LANG_EN;
    static Ref<JagString> LANG_DE;
    static Ref<JagString> LANG_FR;
    static JArray<Ref<JagString>> LANGUAGES;

    LangUtils();
    virtual ~LangUtils();

    static int getLanguageId(Ref<JagString> language);

    static void clinit();
};

} // namespace rt4

#endif
