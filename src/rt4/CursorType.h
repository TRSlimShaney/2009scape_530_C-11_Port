#ifndef RT4_CURSORTYPE_H
#define RT4_CURSORTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SoftwareSprite;

class CursorType : public jvm::JObject {
public:
    int hotSpotY{};
    int hotSpotX{};
    int spriteId{};

    CursorType();
    virtual ~CursorType();

    jvm::Ref<SoftwareSprite> getSprite();
    void decode(jvm::Ref<Buffer> buf, int id);
    void decode(int id, int opcode, jvm::Ref<Buffer> buf);
};

} // namespace rt4

#endif
