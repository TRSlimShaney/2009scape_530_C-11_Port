// rt4/LightType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LightType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LightType -------------------------------------------------------------

LightType::LightType() {
}

LightType::~LightType() {
}

// client!ic.a (ILclient!wa;I)V
void LightType::decode(jvm::Ref<Buffer> buf, jint id) {
    while (true) {
        jint opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buf, id);
    }
}

// client!ic.a (ILclient!wa;IZ)V
void LightType::decode(jint opcode, jvm::Ref<Buffer> buf, jint id) {
    if (opcode == 1) {
        this->flickerType = buf->g1();
    } else if (opcode == 2) {
        this->flickerSpeed = buf->g2();
    } else if (opcode == 3) {
        this->alphaMin = buf->g2();
    } else if (opcode == 4) {
        this->alphaMax = buf->g2b();
    }
}


} // namespace rt4
