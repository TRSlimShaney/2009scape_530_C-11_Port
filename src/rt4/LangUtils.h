#ifndef RT4_LANGUTILS_H
#define RT4_LANGUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class LangUtils : public jvm::JObject {
public:
    static jvm::Ref<JagString> LANG_PT;
    static jvm::Ref<JagString> LANG_EN;
    static jvm::Ref<JagString> LANG_DE;
    static jvm::Ref<JagString> LANG_FR;
    static jvm::JArray<jvm::Ref<JagString> > LANGUAGES;

    LangUtils();
    virtual ~LangUtils();

    static int getLanguageId(jvm::Ref<JagString> language);

    static void clinit();
};

} // namespace rt4

#endif
