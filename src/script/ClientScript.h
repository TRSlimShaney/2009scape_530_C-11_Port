#ifndef RT4_CLIENTSCRIPT_H
#define RT4_CLIENTSCRIPT_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class IntNode;
template <typename T> class HashTable;
class JagString;

class ClientScript : public SecondaryNode {
public:
    int intArgs{};
    int intLocals{};
    int stringArgs{};
    JArray<int> opcodes;
    JArray<Ref<HashTable<IntNode>>> switchTables;
    Ref<JagString> name;
    int stringLocals{};
    JArray<Ref<JagString>> stringOperands;
    JArray<int> intOperands;

    ClientScript();
    virtual ~ClientScript();
};

} // namespace rt4

#endif
