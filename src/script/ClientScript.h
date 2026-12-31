#ifndef RT4_CLIENTSCRIPT_H
#define RT4_CLIENTSCRIPT_H

#include <cstdint>
#include <unordered_map>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

// A script of an interface: instructions with an operand each, and how many numbers and texts it takes
// (args) and works with, these included (locals).
class ClientScript : public Object {
public:
    int id = -1;
    typedef std::unordered_map<int, int> SwitchTable;  // how far to jump for each value

    Text name;
    int intArgs = 0, stringArgs = 0;
    int intLocals = 0, stringLocals = 0;
    enum { PUSH_STRING = 3 };  // the only instruction with a text
    UniqueArray<uint16_t> opcodes;
    UniqueArray<int> intOperands;  // of PUSH_STRING: which of the texts
    UniqueArray<Text> texts;
    UniqueArray<SwitchTable> switchTables;
};

} // namespace rt4

#endif
