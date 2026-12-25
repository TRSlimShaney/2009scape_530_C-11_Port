#ifndef RT4_EQUIPMENT_H
#define RT4_EQUIPMENT_H

#include "jvm/jvm.h"

namespace rt4 {

class Equipment : public jvm::JObject {
public:
    static jvm::JArray<int> objIds;

    Equipment();
    virtual ~Equipment();

    static void init();
};

} // namespace rt4

#endif
