#include "core/LangUtils.h"

#include "core/JagString.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<JagString> LangUtils::LANG_PT;
Ref<JagString> LangUtils::LANG_EN;
Ref<JagString> LangUtils::LANG_DE;
Ref<JagString> LangUtils::LANG_FR;
JArray<Ref<JagString>> LangUtils::LANGUAGES;

int LangUtils::getLanguageId(Ref<JagString> language) {
    for (int i = 0; i < LANGUAGES.length(); i++) {
        if (LANGUAGES[i]->equalsIgnoreCase(language)) {
            return i;
        }
    }
    return -1;
}

void LangUtils::clinit() {
    LANG_PT = JagString::text("pt");
    LANG_EN = JagString::text("en");
    LANG_DE = JagString::text("de");
    LANG_FR = JagString::text("fr");
    LANGUAGES = JArray<Ref<JagString>>{LangUtils::LANG_EN, LangUtils::LANG_DE, LangUtils::LANG_FR, LangUtils::LANG_PT};
}

} // namespace rt4
