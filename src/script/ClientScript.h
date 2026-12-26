#ifndef RT4_CLIENTSCRIPT_H
#define RT4_CLIENTSCRIPT_H

#include "core/Array.h"
#include "core/Text.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class IntNode;
template <typename T> class HashTable;

class ClientScript : public SecondaryNode {
public:
    int intArgs{};
    int intLocals{};
    int stringArgs{};
    Array<int> opcodes;
    Array<Ref<HashTable<IntNode>>> switchTables;
    Text name;
    int stringLocals{};
    Array<Text> stringOperands;
    Array<int> intOperands;

    ClientScript();
    virtual ~ClientScript();
};

} // namespace rt4

#endif
