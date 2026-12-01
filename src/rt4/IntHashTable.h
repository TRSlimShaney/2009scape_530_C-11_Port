// rt4/IntHashTable.java -> C++11. Hand-ported.
#ifndef RT4_INTHASHTABLE_H
#define RT4_INTHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

// client!jg
class IntHashTable : public jvm::JObject {  // Java class
public:
    jvm::JArray<jint> table;  // client!jg.f [I

    explicit IntHashTable(jvm::JArray<jint> keys);  // client!jg.<init> ([I)V
    virtual ~IntHashTable();

    jint get(jint key);  // client!jg.a (II)I
};

} // namespace rt4

#endif
