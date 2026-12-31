// A number or a text: what an interface script is called with.
#ifndef RT4_SCRIPT_SCRIPTVALUE_H
#define RT4_SCRIPT_SCRIPTVALUE_H

#include "core/Array.h"
#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

struct ScriptValue {
    ScriptValue() : kind(NONE), number(0) {}
    ScriptValue(int number) : kind(NUMBER), number(number) {}
    ScriptValue(const Text& text) : kind(TEXT), number(0) {
        if (text != nullptr) text_ = makeRef<Shared>(text);
    }

    bool isNumber() const { return kind == NUMBER; }
    bool isText() const { return text_ != nullptr; }
    const Text& text() const { return text_->text; }  // of one that is a text

    enum { NONE, NUMBER, TEXT } kind;
    int number;

private:
    // There are thousands of these, most of them numbers, so a text isn't kept in each.
    struct Shared : Object {
        const Text text;
        explicit Shared(const Text& text) : text(text) {}
    };
    Ref<Shared> text_;
};

// A script and what it is called with: the script's number comes first.
typedef Array<ScriptValue> ScriptCall;

} // namespace rt4

#endif
