#ifndef RT4_VARBITTYPE_H
#define RT4_VARBITTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class VarbitType : public ConfigType {
public:
    int startBit{};
    int endBit{};
    int baseVar{};

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
