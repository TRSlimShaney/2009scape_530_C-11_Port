#ifndef RT4_INTHASHTABLE_H
#define RT4_INTHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class IntHashTable : public Object {
public:
    Array<int> table;

    explicit IntHashTable(Array<int> keys);

    int get(int key);
};

} // namespace rt4

#endif
