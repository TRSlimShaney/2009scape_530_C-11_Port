#ifndef RT4_INTHASHTABLE_H
#define RT4_INTHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class IntHashTable : public jvm::JObject {
public:
    JArray<int> table;

    explicit IntHashTable(JArray<int> keys);
    virtual ~IntHashTable();

    int get(int key);
};

} // namespace rt4

#endif
