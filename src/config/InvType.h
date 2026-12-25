#ifndef RT4_INVTYPE_H
#define RT4_INVTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class InvType : public ConfigType {
public:
    int size = 0;

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
