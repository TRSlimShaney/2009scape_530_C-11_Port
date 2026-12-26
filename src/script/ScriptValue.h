// A number or a text: what an interface script is called with.
#ifndef RT4_SCRIPT_SCRIPTVALUE_H
#define RT4_SCRIPT_SCRIPTVALUE_H

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

struct ScriptValue {
    ScriptValue() : kind(NONE), number(0) {}
    ScriptValue(int number) : kind(NUMBER), number(number) {}
    ScriptValue(const Text& text) : kind(TEXT), number(0), text(text) {}

    bool isNumber() const { return kind == NUMBER; }
    bool isText() const { return kind == TEXT && text != nullptr; }

    enum { NONE, NUMBER, TEXT } kind;
    int number;
    Text text;
};

// A script and what it is called with: the script's number comes first.
typedef Array<ScriptValue> ScriptCall;

} // namespace rt4

#endif
