#include "config/LightType.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void LightType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        flickerType = buffer.g1();
    } else if (field == 2) {
        flickerSpeed = buffer.g2();
    } else if (field == 3) {
        alphaMin = buffer.g2();
    } else if (field == 4) {
        alphaMax = buffer.g2b();
    }
}

} // namespace rt4
