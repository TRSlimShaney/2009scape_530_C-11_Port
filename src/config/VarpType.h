#ifndef RT4_VARPTYPE_H
#define RT4_VARPTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class VarpType : public ConfigType {
public:
    int clientCode = 0;

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
