// Text as the Java programs of tools/java-oracle write it: the original client's literals, in which
// a character from ( to - and the one after it stand for one other character (")4" is "/").
#ifndef RT4_TESTS_JAVATEXT_H
#define RT4_TESTS_JAVATEXT_H

#include <string>

#include "core/JagString.h"

inline jvm::Ref<rt4::JagString> javaText(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        int c = (unsigned char)s[i];
        if (c >= 40 && c <= 45) {
            if (++i == s.size()) break;
            c = (unsigned char)s[i] + (c - 40) * 43 - 48;
        }
        out += (char)c;
    }
    return rt4::JagString::text(out);
}

#endif
