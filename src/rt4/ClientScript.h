#ifndef RT4_CLIENTSCRIPT_H
#define RT4_CLIENTSCRIPT_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class HashTable;
class JagString;

class ClientScript : public SecondaryNode {
public:
    int intArgs{};
    int intLocals{};
    int stringArgs{};
    jvm::JArray<int> opcodes;
    jvm::JArray<jvm::Ref<HashTable> > switchTables;
    jvm::Ref<JagString> name;
    int stringLocals{};
    jvm::JArray<jvm::Ref<JagString> > stringOperands;
    jvm::JArray<int> intOperands;

    ClientScript();
    virtual ~ClientScript();

};

} // namespace rt4

#endif
