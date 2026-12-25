#include "rt4/FloType.h"

#include "rt4/Buffer.h"
#include "rt4/ColorUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int FloType::waterOverlayId = 0;

FloType::FloType() {
}

FloType::~FloType() {
}

int FloType::decodeColor(int color) {
    return color == 16711935 ? -1 : ColorUtils::rgbToHsl(color);
}

void FloType::decode(jvm::Ref<Buffer> buffer, int id) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer, id);
    }
}

void FloType::decode(int opcode, jvm::Ref<Buffer> buffer, int id) {
    if (opcode == 1) {
        baseColor = decodeColor(buffer->g3());
    } else if (opcode == 2) {
        texture = buffer->g1();
    } else if (opcode == 3) {
        texture = buffer->g2();
        if (texture == 65535) {
            texture = -1;
        }
    } else if (opcode == 5) {
        occludeUnderlay = false;
    } else if (opcode == 7) {
        secondaryColor = decodeColor(buffer->g3());
    } else if (opcode == 8) {
        waterOverlayId = id;
    } else if (opcode == 9) {
        textureScale = buffer->g2();
    } else if (opcode == 10) {
        castsShadow = false;
    } else if (opcode == 11) {
        textureBrightness = buffer->g1();
    } else if (opcode == 12) {
        blendTexture = true;
    } else if (opcode == 13) {
        waterColor = buffer->g3();
    } else if (opcode == 14) {
        waterOpacity = buffer->g1();
    }
}

} // namespace rt4
