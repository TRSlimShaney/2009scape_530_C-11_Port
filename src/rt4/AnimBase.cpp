#include "rt4/AnimBase.h"

#include "rt4/Buffer.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

AnimBase::AnimBase(int id, JArray<int8_t> bytes) {
    this->id = id;
    Ref<Buffer> buffer = jnew<Buffer>(bytes);
    transforms = buffer->g1();
    bones = JArray<JArray<int>>(transforms);
    types = JArray<int>(transforms);
    shadow = JArray<bool>(transforms);
    parts = JArray<int>(transforms);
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
        bones[i] = JArray<int>(buffer->g1());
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
