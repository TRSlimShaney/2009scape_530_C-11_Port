#ifndef RT4_CHARUTILS_H
#define RT4_CHARUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class CharUtils : public jvm::JObject {
public:
    CharUtils();
    virtual ~CharUtils();

    static bool isLetter(int c);
    static bool isDigit(int c);
    static bool isLetterOrDigit(int c);
    static bool isValidChar(int c);
    static int toUpperCase(int c);
    static int toLowerCase(int c);
};

} // namespace rt4

#endif
