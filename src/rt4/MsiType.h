#ifndef RT4_MSITYPE_H
#define RT4_MSITYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SoftwareIndexedSprite;

class MsiType : public jvm::JObject {
public:
    int tintColor{};
    int spriteId{};
    bool stretchToTile = false;

    MsiType();
    virtual ~MsiType();

    void decode(Ref<Buffer> buf, int id);
    Ref<SoftwareIndexedSprite> getSprite(int rotation);
    void decodeOpcode(int opcode, Ref<Buffer> buf, int id);
};

} // namespace rt4

#endif
