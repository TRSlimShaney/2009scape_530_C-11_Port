#ifndef RT4_INTHASHTABLE_H
#define RT4_INTHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class IntHashTable : public jvm::JObject {
public:
    jvm::JArray<int> table;

    explicit IntHashTable(jvm::JArray<int> keys);
    virtual ~IntHashTable();

    int get(int key);
};

} // namespace rt4

#endif
