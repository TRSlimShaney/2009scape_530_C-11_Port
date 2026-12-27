#include "config/FloType.h"

#include "client/Client.h"
#include "config/FloTypeList.h"

#include "core/Buffer.h"
#include "core/ColorUtils.h"

namespace rt4 {


int FloType::decodeColor(int color) {
    return color == 16711935 ? -1 : colors::rgbToHsl(color);
}

void FloType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        baseColor = decodeColor(buffer.g3());
    } else if (field == 2) {
        texture = buffer.g1();
    } else if (field == 3) {
        texture = buffer.g2();
        if (texture == 65535) {
            texture = -1;
        }
    } else if (field == 5) {
        occludeUnderlay = false;
    } else if (field == 7) {
        secondaryColor = decodeColor(buffer.g3());
    } else if (field == 8) {
        theClient().floTypes.waterOverlayId = id;
    } else if (field == 9) {
        textureScale = buffer.g2();
    } else if (field == 10) {
        castsShadow = false;
    } else if (field == 11) {
        textureBrightness = buffer.g1();
    } else if (field == 12) {
        blendTexture = true;
    } else if (field == 13) {
        waterColor = buffer.g3();
    } else if (field == 14) {
        waterOpacity = buffer.g1();
    }
}

} // namespace rt4
