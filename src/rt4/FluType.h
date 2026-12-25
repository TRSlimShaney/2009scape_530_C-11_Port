#ifndef RT4_FLUTYPE_H
#define RT4_FLUTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class FluType : public jvm::JObject {
public:
    int saturation{};
    int weightedHue{};
    int lightness{};
    int chroma{};
    int color = 0;
    int texture = -1;
    int textureScale = 128;
    bool blockShadow = true;

    FluType();
    virtual ~FluType();

    void rgbToHsl(int rgb);
    void decode(int id, jvm::Ref<Buffer> buffer);
    void decode(int opcode, jvm::Ref<Buffer> buffer, int id);
};

} // namespace rt4

#endif
