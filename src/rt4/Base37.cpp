#include "rt4/Base37.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int8_t> Base37::DECODE_CHARS;

Base37::Base37() {
}

Base37::~Base37() {
}

jvm::Ref<JagString> Base37::decode37(int64_t value) {
    if (value <= 0LL || value >= 6582952005840035281LL) {
        return nullptr;
    } else if (value % 37LL == 0LL) {
        return nullptr;
    } else {
        int len = 0;
        int64_t temp = value;
        while (temp != 0LL) {
            temp /= 37LL;
            len++;
        }
        JArray<int8_t> chars(len);
        while (value != 0LL) {
            int64_t prev = value;
            value /= 37LL;
            len--;
            chars[len] = DECODE_CHARS[(int)(prev - value * 37LL)];
        }
        Ref<JagString> result = jnew<JagString>();
        result->chars = chars;
        result->length_ = chars.length();
        return result;
    }
}

// static initializers, in Java's textual order
void Base37::clinit() {
    DECODE_CHARS = jvm::JArray<int8_t>{(int8_t)95, (int8_t)97, (int8_t)98, (int8_t)99, (int8_t)100, (int8_t)101, (int8_t)102, (int8_t)103, (int8_t)104,
        (int8_t)105, (int8_t)106, (int8_t)107, (int8_t)108, (int8_t)109, (int8_t)110, (int8_t)111, (int8_t)112, (int8_t)113,
        (int8_t)114, (int8_t)115, (int8_t)116, (int8_t)117, (int8_t)118, (int8_t)119, (int8_t)120, (int8_t)121, (int8_t)122,
        (int8_t)48, (int8_t)49, (int8_t)50, (int8_t)51, (int8_t)52, (int8_t)53, (int8_t)54, (int8_t)55, (int8_t)56, (int8_t)57};
}

} // namespace rt4
