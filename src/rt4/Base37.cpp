// rt4/Base37.java -> C++11. Hand-ported.
#include "rt4/Base37.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Base37 ----------------------------------------------------------------

jvm::JArray<jbyte> Base37::DECODE_CHARS;

Base37::Base37() {
}

Base37::~Base37() {
}

// client!ge.a (IJ)Lclient!na;
jvm::Ref<JagString> Base37::decode37(jlong value) {
    if (value <= 0LL || value >= 6582952005840035281LL) {
        return nullptr;
    } else if (value % 37LL == 0LL) {
        return nullptr;
    } else {
        jint len = 0;
        jlong temp = value;
        while (temp != 0LL) {
            temp /= 37LL;
            len++;
        }
        JArray<jbyte> chars(len);
        while (value != 0LL) {
            jlong prev = value;
            value /= 37LL;
            len--;
            chars[len] = DECODE_CHARS[(jint)(prev - value * 37LL)];
        }
        Ref<JagString> result = jnew<JagString>();
        result->chars = chars;
        result->length_ = chars.length();
        return result;
    }
}

// static initializers, in Java's textual order
void Base37::clinit() {
    DECODE_CHARS = jvm::JArray<jbyte>{(jbyte)95, (jbyte)97, (jbyte)98, (jbyte)99, (jbyte)100, (jbyte)101, (jbyte)102, (jbyte)103, (jbyte)104,
        (jbyte)105, (jbyte)106, (jbyte)107, (jbyte)108, (jbyte)109, (jbyte)110, (jbyte)111, (jbyte)112, (jbyte)113,
        (jbyte)114, (jbyte)115, (jbyte)116, (jbyte)117, (jbyte)118, (jbyte)119, (jbyte)120, (jbyte)121, (jbyte)122,
        (jbyte)48, (jbyte)49, (jbyte)50, (jbyte)51, (jbyte)52, (jbyte)53, (jbyte)54, (jbyte)55, (jbyte)56, (jbyte)57};
}


} // namespace rt4
