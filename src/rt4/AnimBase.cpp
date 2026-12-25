#include "rt4/AnimBase.h"

#include "rt4/Buffer.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

AnimBase::AnimBase(int id, jvm::JArray<int8_t> bytes) {
    this->id = id;
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
    transforms = buffer->g1();
    bones = jvm::JArray<jvm::JArray<int> >(transforms);
    types = jvm::JArray<int>(transforms);
    shadow = jvm::JArray<bool>(transforms);
    parts = jvm::JArray<int>(transforms);
    int i = 0;
    for (i = 0; i < transforms; i++) {
        types[i] = buffer->g1();
    }
    for (i = 0; i < transforms; i++) {
        shadow[i] = buffer->g1() == 1;
    }
    for (i = 0; i < transforms; i++) {
        parts[i] = buffer->g2();
    }
    for (i = 0; i < transforms; i++) {
        bones[i] = jvm::JArray<int>(buffer->g1());
    }
    for (i = 0; i < transforms; i++) {
        for (int j = 0; j < bones[i].length(); j++) {
            bones[i][j] = buffer->g1();
        }
    }
}

AnimBase::~AnimBase() {
}

} // namespace rt4
