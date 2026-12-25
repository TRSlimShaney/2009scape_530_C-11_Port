#include "rt4/AnimFrameset.h"

#include "rt4/AnimBase.h"
#include "rt4/AnimFrame.h"
#include "rt4/Js5.h"
#include "rt4/LinkedList.h"
#include "rt4/Node.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

AnimFrameset::AnimFrameset(jvm::Ref<Js5> animsArchive, jvm::Ref<Js5> basesArchive, int id, bool unused) {
    jvm::Ref<LinkedList> bases = jvm::jnew<LinkedList>();
    int capacity = animsArchive->getGroupCapacity(id);
    frames = jvm::JArray<jvm::Ref<AnimFrame> >(capacity);
    jvm::JArray<int> fileIds = animsArchive->getFileIds(id);
    for (int i = 0; i < fileIds.length(); i++) {
        jvm::JArray<int8_t> bytes = animsArchive->fetchFile(id, fileIds[i]);
        int baseId = (bytes[1] & 0xFF) | ((bytes[0] & 0xFF) << 8);
        jvm::Ref<AnimBase> b = jvm::jcast<AnimBase>(bases->head());
        jvm::Ref<AnimBase> base = nullptr;
        while (b != nullptr) {
            if (b->id == baseId) {
                base = b;
                break;
            }
            b = jvm::jcast<AnimBase>(bases->next());
        }
        if (base == nullptr) {
            jvm::JArray<int8_t> baseBytes = basesArchive->fetchFileNoDiscard(0, baseId);
            base = jvm::jnew<AnimBase>(baseId, baseBytes);
            bases->addTail(base);
        }
        frames[fileIds[i]] = jvm::jnew<AnimFrame>(bytes, base);
    }
}

AnimFrameset::~AnimFrameset() {
}

jvm::Ref<AnimFrameset> AnimFrameset::create(jvm::Ref<Js5> animsArchive, jvm::Ref<Js5> basesArchive, int id) {
    bool ready = true;
    jvm::JArray<int> fileIds = animsArchive->getFileIds(id);
    for (int i = 0; i < fileIds.length(); i++) {
        jvm::JArray<int8_t> bytes = animsArchive->fetchFileNoDiscard(fileIds[i], id);
        if (bytes == nullptr) {
            ready = false;
        } else {
            int baseId = ((bytes[0] & 0xFF) << 8) | (bytes[1] & 0xFF);
            jvm::JArray<int8_t> baseBytes = basesArchive->fetchFileNoDiscard(0, baseId);
            if (baseBytes == nullptr) {
                ready = false;
            }
        }
    }
    if (!ready) {
        return nullptr;
    }
    try {
        return jvm::jnew<AnimFrameset>(animsArchive, basesArchive, id, false);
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
