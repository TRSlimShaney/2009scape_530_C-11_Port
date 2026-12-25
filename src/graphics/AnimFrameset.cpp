#include "graphics/AnimFrameset.h"

#include "cache/Js5.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "graphics/AnimBase.h"
#include "graphics/AnimFrame.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

AnimFrameset::AnimFrameset(Ref<Js5> animsArchive, Ref<Js5> basesArchive, int id, bool unused) {
    Ref<LinkedList> bases = jnew<LinkedList>();
    int capacity = animsArchive->getGroupCapacity(id);
    frames = JArray<Ref<AnimFrame>>(capacity);
    JArray<int> fileIds = animsArchive->getFileIds(id);
    for (int i = 0; i < fileIds.length(); i++) {
        JArray<int8_t> bytes = animsArchive->fetchFile(id, fileIds[i]);
        int baseId = (bytes[1] & 0xFF) | ((bytes[0] & 0xFF) << 8);
        Ref<AnimBase> b = jcast<AnimBase>(bases->head());
        Ref<AnimBase> base = nullptr;
        while (b != nullptr) {
            if (b->id == baseId) {
                base = b;
                break;
            }
            b = jcast<AnimBase>(bases->next());
        }
        if (base == nullptr) {
            JArray<int8_t> baseBytes = basesArchive->fetchFileNoDiscard(0, baseId);
            base = jnew<AnimBase>(baseId, baseBytes);
            bases->addTail(base);
        }
        frames[fileIds[i]] = jnew<AnimFrame>(bytes, base);
    }
}

AnimFrameset::~AnimFrameset() = default;

Ref<AnimFrameset> AnimFrameset::create(Ref<Js5> animsArchive, Ref<Js5> basesArchive, int id) {
    bool ready = true;
    JArray<int> fileIds = animsArchive->getFileIds(id);
    for (int i = 0; i < fileIds.length(); i++) {
        JArray<int8_t> bytes = animsArchive->fetchFileNoDiscard(fileIds[i], id);
        if (bytes == nullptr) {
            ready = false;
        } else {
            int baseId = ((bytes[0] & 0xFF) << 8) | (bytes[1] & 0xFF);
            JArray<int8_t> baseBytes = basesArchive->fetchFileNoDiscard(0, baseId);
            if (baseBytes == nullptr) {
                ready = false;
            }
        }
    }
    if (!ready) {
        return nullptr;
    }
    try {
        return jnew<AnimFrameset>(animsArchive, basesArchive, id, false);
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        return nullptr;
    }
}

bool AnimFrameset::isAlphaTransformed(int frame) {
    return frames[frame]->transformsAlpha;
}

bool AnimFrameset::isColorTransformed(int frame) {
    return frames[frame]->transformsColor;
}

} // namespace rt4
