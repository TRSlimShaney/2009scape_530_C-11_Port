#ifndef RT4_WORLDINFO_H
#define RT4_WORLDINFO_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class WorldInfo : public jvm::JObject {
public:
    int flag{};
    Text name;

    WorldInfo();
    virtual ~WorldInfo();
};

} // namespace rt4

#endif
