#include "rt4/LightType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

LightType::LightType() {
}

LightType::~LightType() {
}

void LightType::decode(jvm::Ref<Buffer> buf, int id) {
    while (true) {
        int opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buf, id);
    }
}

void LightType::decode(int opcode, jvm::Ref<Buffer> buf, int id) {
    if (opcode == 1) {
        flickerType = buf->g1();
    } else if (opcode == 2) {
        flickerSpeed = buf->g2();
    } else if (opcode == 3) {
        alphaMin = buf->g2();
    } else if (opcode == 4) {
        alphaMax = buf->g2b();
    }
}

} // namespace rt4
