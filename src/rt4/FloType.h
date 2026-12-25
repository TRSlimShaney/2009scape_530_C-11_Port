#ifndef RT4_FLOTYPE_H
#define RT4_FLOTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class FloType : public jvm::JObject {
public:
    static int waterOverlayId;
    bool blendTexture = false;
    bool castsShadow = true;
    int texture = -1;
    int textureScale = 128;
    int textureBrightness = 8;
    int waterOpacity = 16;
    int secondaryColor = -1;
    bool occludeUnderlay = true;
    int baseColor = 0;
    int waterColor = 1190717;

    FloType();
    virtual ~FloType();

    static int decodeColor(int color);
    void decode(jvm::Ref<Buffer> buffer, int id);
    void decode(int opcode, jvm::Ref<Buffer> buffer, int id);
};

} // namespace rt4

#endif
