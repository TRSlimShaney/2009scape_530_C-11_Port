// rt4/FloType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FloType.h"

#include "rt4/Buffer.h"
#include "rt4/ColorUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FloType ---------------------------------------------------------------

jint FloType::waterOverlayId = 0;

FloType::FloType() {
}

FloType::~FloType() {
}

// client!be.a (II)I
jint FloType::decodeColor(jint color) {
    return color == 16711935 ? -1 : ColorUtils::rgbToHsl(color);
}

// client!wl.a (ILclient!wa;I)V
void FloType::decode(jvm::Ref<Buffer> buffer, jint id) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buffer, id);
    }
}

// client!wl.a (IILclient!wa;I)V
void FloType::decode(jint opcode, jvm::Ref<Buffer> buffer, jint id) {
    if (opcode == 1) {
        this->baseColor = FloType::decodeColor(buffer->g3());
    } else if (opcode == 2) {
        this->texture = buffer->g1();
    } else if (opcode == 3) {
        this->texture = buffer->g2();
        if (this->texture == 65535) {
            this->texture = -1;
        }
    } else if (opcode == 5) {
        this->occludeUnderlay = false;
    } else if (opcode == 7) {
        this->secondaryColor = FloType::decodeColor(buffer->g3());
    } else if (opcode == 8) {
        FloType::waterOverlayId = id;
    } else if (opcode == 9) {
        this->textureScale = buffer->g2();
    } else if (opcode == 10) {
        this->castsShadow = false;
    } else if (opcode == 11) {
        this->textureBrightness = buffer->g1();
    } else if (opcode == 12) {
        this->blendTexture = true;
    } else if (opcode == 13) {
        this->waterColor = buffer->g3();
    } else if (opcode == 14) {
        this->waterOpacity = buffer->g1();
    }
}


} // namespace rt4
