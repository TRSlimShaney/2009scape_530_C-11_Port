#ifndef RT4_MSITYPE_H
#define RT4_MSITYPE_H

#include "config/ConfigType.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class Buffer;
class SoftwareIndexedSprite;

class MsiType : public ConfigType {
public:
    int tintColor{};
    int spriteId{};
    bool stretchToTile = false;

    Ref<SoftwareIndexedSprite> getSprite(Client& client, int rotation);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
