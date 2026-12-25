#ifndef RT4_WORLDINFO_H
#define RT4_WORLDINFO_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class WorldInfo : public jvm::JObject {
public:
    int flag{};
    jvm::Ref<JagString> name;

    WorldInfo();
    virtual ~WorldInfo();

};

} // namespace rt4

#endif
