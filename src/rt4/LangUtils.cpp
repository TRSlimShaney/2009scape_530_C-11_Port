// rt4/LangUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LangUtils.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LangUtils -------------------------------------------------------------

jvm::Ref<JagString> LangUtils::LANG_PT;
jvm::Ref<JagString> LangUtils::LANG_EN;
jvm::Ref<JagString> LangUtils::LANG_DE;
jvm::Ref<JagString> LangUtils::LANG_FR;
jvm::JArray<jvm::Ref<JagString> > LangUtils::LANGUAGES;

LangUtils::LangUtils() {
}

LangUtils::~LangUtils() {
}

// client!hm.a (Lclient!na;B)I
jint LangUtils::getLanguageId(jvm::Ref<JagString> language) {
    for (jint i = 0; i < LangUtils::LANGUAGES.length(); i++) {
        if (LangUtils::LANGUAGES[i]->equalsIgnoreCase(language)) {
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
    LANGUAGES = jvm::JArray<jvm::Ref<JagString> >{LangUtils::LANG_EN, LangUtils::LANG_DE, LangUtils::LANG_FR, LangUtils::LANG_PT};
}


} // namespace rt4
