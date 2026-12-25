#include "rt4/LangUtils.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<JagString> LangUtils::LANG_PT;
Ref<JagString> LangUtils::LANG_EN;
Ref<JagString> LangUtils::LANG_DE;
Ref<JagString> LangUtils::LANG_FR;
JArray<Ref<JagString>> LangUtils::LANGUAGES;

LangUtils::LangUtils() {
}

LangUtils::~LangUtils() {
}

int LangUtils::getLanguageId(Ref<JagString> language) {
    for (int i = 0; i < LANGUAGES.length(); i++) {
        if (LANGUAGES[i]->equalsIgnoreCase(language)) {
            return i;
        }
    }
    return -1;
}

// static initializers, in Java's textual order
void LangUtils::clinit() {
    LANG_PT = JagString::parse(jvm::String("pt"));
    LANG_EN = JagString::parse(jvm::String("en"));
    LANG_DE = JagString::parse(jvm::String("de"));
    LANG_FR = JagString::parse(jvm::String("fr"));
    LANGUAGES = JArray<Ref<JagString>>{LangUtils::LANG_EN, LangUtils::LANG_DE, LangUtils::LANG_FR, LangUtils::LANG_PT};
}

} // namespace rt4
