#ifndef RT4_CLIENTSCRIPT_H
#define RT4_CLIENTSCRIPT_H

#include <unordered_map>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/SecondaryNode.h"
#include "core/Text.h"

namespace rt4 {

// A script of an interface: instructions with an operand each, and how many numbers and texts it takes
// (args) and works with, these included (locals).
class ClientScript : public SecondaryNode {
public:
    typedef std::unordered_map<int, int> SwitchTable;  // how far to jump for each value

    Text name;
    int intArgs = 0, stringArgs = 0;
    int intLocals = 0, stringLocals = 0;
    UniqueArray<int> opcodes;
    UniqueArray<int> intOperands;
    UniqueArray<Text> stringOperands;
    UniqueArray<SwitchTable> switchTables;
};

} // namespace rt4

#endif
