// rt4/CharUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/CharUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- CharUtils -------------------------------------------------------------

CharUtils::CharUtils() {
}

CharUtils::~CharUtils() {
}

// client!va.a (IB)Z
jboolean CharUtils::isLetter(jint c) {
    return (c >= 97 && c <= 122) || (c >= 65 && c <= 90);
}

// client!bn.d (II)Z
jboolean CharUtils::isDigit(jint c) {
    return c >= 48 && c <= 57;
}

// client!gj.a (II)Z
jboolean CharUtils::isLetterOrDigit(jint c) {
    if (c >= 97 && c <= 122) {
        return true;
    } else if (c >= 65 && c <= 90) {
        return true;
    } else {
        return c >= 48 && c <= 57;
    }
}

// client!we.b (II)Z
jboolean CharUtils::isValidChar(jint c) {
    if (c >= 32 && c <= 126) {
        return true;
    } else if (c >= 160 && c <= 255) {
        return true;
    } else {
        return (c == 128) || (c == 140) || (c == 151) || (c == 156) || (c == 159);
    }
}

// client!ld.a (IB)I
jint CharUtils::toUpperCase(jint c) {
    if ((c >= 97 && c <= 122) || (c >= 224 && c <= 254 && c != 247)) {
        return c - 32;
    } else if (c == 255) {
        return 159;
    } else if (c == 156) {
        return 140;
    } else {
        return c;
    }
}

// client!sk.c (II)I
jint CharUtils::toLowerCase(jint c) {
    if ((c >= 65 && c <= 90) || (c >= 192 && c <= 222 && c != 215)) {
        return c + 32;
    } else if (c == 159) {
        return 255;
    } else if (c == 140) {
        return 156;
    } else {
        return c;
    }
}


} // namespace rt4
