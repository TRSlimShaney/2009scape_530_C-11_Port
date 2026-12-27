#ifndef RT4_CURSORTYPE_H
#define RT4_CURSORTYPE_H

#include "config/ConfigType.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class Buffer;
class SoftwareSprite;

class CursorType : public ConfigType {
public:
    int hotSpotY{};
    int hotSpotX{};
    int spriteId{};

    Ref<SoftwareSprite> getSprite(Client& client);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
