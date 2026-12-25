#include "graphics/AnimBase.h"

#include "core/Buffer.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

AnimBase::AnimBase(int id, Array<int8_t> bytes) {
    this->id = id;
    Ref<Buffer> buffer = makeRef<Buffer>(bytes);
    transforms = buffer->g1();
    bones = Array<Array<int>>(transforms);
    types = Array<int>(transforms);
    shadow = Array<bool>(transforms);
    parts = Array<int>(transforms);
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
        bones[i] = Array<int>(buffer->g1());
    }
    for (i = 0; i < transforms; i++) {
        for (int j = 0; j < bones[i].length(); j++) {
            bones[i][j] = buffer->g1();
        }
    }
}

} // namespace rt4
