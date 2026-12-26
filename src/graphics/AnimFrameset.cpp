#include "graphics/AnimFrameset.h"

#include <map>

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "jvm/jvm.h"

namespace rt4 {

AnimBase::AnimBase(int id, const Array<int8_t>& bytes) : id(id) {
    Buffer buffer(bytes);
    groups = Array<Group>(buffer.g1());
    for (Group& group : groups) group.type = buffer.g1();
    for (Group& group : groups) group.movesShadow = buffer.g1() == 1;
    for (Group& group : groups) group.parts = buffer.g2();
    for (Group& group : groups) group.bones = Array<int>(buffer.g1());
    for (Group& group : groups) {
        for (int& bone : group.bones) bone = buffer.g1();
    }
}

AnimFrame::AnimFrame(const Array<int8_t>& bytes, const Ref<AnimBase>& base) : base(base) {
    Buffer header(bytes), values(bytes);
    header.offset = 2;
    const int count = header.g1();
    values.offset = header.offset + count;
    int origin = -1, usedOrigin = -1;
    for (int i = 0; i < count; i++) {
        const int type = base->groups[i].type;
        if (type == transformation::ORIGIN) origin = i;
        const int has = header.g1();
        if (has == 0) continue;
        if (type == transformation::ORIGIN) usedOrigin = i;
        const auto read = [&](int axis) -> int16_t {
            return (int16_t)((has & axis) != 0 ? values.gsmart() : type == transformation::SCALE ? 128 : 0);
        };
        Move move;
        move.group = (int16_t)i;
        move.x = read(1);
        move.y = read(2);
        move.z = read(4);
        move.flags = (int8_t)(has >> 3 & 3);
        move.origin = -1;
        if (type == transformation::ROTATE) {
            for (int16_t* const angle : {&move.x, &move.y, &move.z}) *angle = (int16_t)(((*angle & 0xFF) << 3) + (*angle >> 8 & 7));
        }
        if ((type == transformation::MOVE || type == transformation::ROTATE || type == transformation::SCALE) && origin > usedOrigin) move.origin = (int16_t)(usedOrigin = origin);
        changesAlpha |= type == transformation::ALPHA;
        changesColors |= type == transformation::COLOR;
        moves.push_back(move);
    }
    if (values.offset != bytes.length()) throw jvm::RuntimeException();
}

Ref<AnimFrameset> AnimFrameset::create(const Ref<Js5>& animsArchive, const Ref<Js5>& basesArchive, int id) {
    const auto baseOf = [](const Array<int8_t>& frame) { return (frame[0] & 0xFF) << 8 | (frame[1] & 0xFF); };
    const Array<int> files = animsArchive->getFileIds(id);
    bool isReady = true;  // asks for everything
    for (const int file : files) {
        const Array<int8_t> bytes = animsArchive->fetchFileNoDiscard(file, id);
        isReady &= bytes != nullptr && basesArchive->fetchFileNoDiscard(0, baseOf(bytes)) != nullptr;
    }
    if (!isReady) return nullptr;
    try {
        std::map<int, Ref<AnimBase>> bases;
        const Ref<AnimFrameset> frameset = makeRef<AnimFrameset>();
        frameset->frames = Array<Ref<AnimFrame>>(animsArchive->getGroupCapacity(id));
        for (const int file : files) {
            const Array<int8_t> bytes = animsArchive->fetchFile(id, file);
            Ref<AnimBase>& base = bases[baseOf(bytes)];
            if (base == nullptr) base = makeRef<AnimBase>(baseOf(bytes), basesArchive->fetchFileNoDiscard(0, baseOf(bytes)));
            frameset->frames[file] = makeRef<AnimFrame>(bytes, base);
        }
        return frameset;
    } catch (const jvm::Exception& e) {
        jvm::printStackTrace(e);
        return nullptr;
    }
}

} // namespace rt4
