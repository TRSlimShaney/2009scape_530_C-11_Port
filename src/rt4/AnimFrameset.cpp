// rt4/AnimFrameset.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- AnimFrameset ----------------------------------------------------------

// client!cl.<init> (Lclient!ve;Lclient!ve;IZ)V
AnimFrameset::AnimFrameset(jvm::Ref<Js5> animsArchive, jvm::Ref<Js5> basesArchive, jint id, jboolean unused) {
    jvm::Ref<LinkedList> bases = jvm::jnew<LinkedList>();
    jint capacity = animsArchive->getGroupCapacity(id);
    this->frames = jvm::JArray<jvm::Ref<AnimFrame> >(capacity);
    jvm::JArray<jint> fileIds = animsArchive->getFileIds(id);
    for (jint i = 0; i < fileIds.length(); i++) {
        jvm::JArray<jbyte> bytes = animsArchive->fetchFile(id, fileIds[i]);
        jint baseId = (bytes[1] & 0xFF) | ((bytes[0] & 0xFF) << 8);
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
            jvm::JArray<jbyte> baseBytes = basesArchive->fetchFileNoDiscard(0, baseId);
            base = jvm::jnew<AnimBase>(baseId, baseBytes);
            bases->addTail(base);
        }
        this->frames[fileIds[i]] = jvm::jnew<AnimFrame>(bytes, base);
    }
}

AnimFrameset::~AnimFrameset() {
}

// client!gn.a (Lclient!ve;ZLclient!ve;BI)Lclient!cl;
jvm::Ref<AnimFrameset> AnimFrameset::create(jvm::Ref<Js5> animsArchive, jvm::Ref<Js5> basesArchive, jint id) {
    jboolean ready = true;
    jvm::JArray<jint> fileIds = animsArchive->getFileIds(id);
    for (jint i = 0; i < fileIds.length(); i++) {
        jvm::JArray<jbyte> bytes = animsArchive->fetchFileNoDiscard(fileIds[i], id);
        if (bytes == nullptr) {
            ready = false;
        } else {
            jint baseId = ((bytes[0] & 0xFF) << 8) | (bytes[1] & 0xFF);
            jvm::JArray<jbyte> baseBytes = basesArchive->fetchFileNoDiscard(0, baseId);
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

// client!cl.c (II)Z
jboolean AnimFrameset::isAlphaTransformed(jint frame) {
    return this->frames[frame]->transformsAlpha;
}

// client!cl.a (IB)Z
jboolean AnimFrameset::isColorTransformed(jint frame) {
    return this->frames[frame]->transformsColor;
}


} // namespace rt4
