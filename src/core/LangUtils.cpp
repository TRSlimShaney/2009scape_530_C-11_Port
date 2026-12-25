#include "core/LangUtils.h"

#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<Text> LangUtils::LANGUAGES;

int LangUtils::getLanguageId(Text language) {
    for (int i = 0; i < LANGUAGES.length(); i++) {
        if (LANGUAGES[i].equalsIgnoreCase(language)) {
            return i;
        }
    }
    return -1;
}

void LangUtils::clinit() {
    LANGUAGES = JArray<Text>{"en", "de", "fr", "pt"};
}

} // namespace rt4
