// rt4/AnimBase.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/AnimBase.h"

#include "rt4/Buffer.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- AnimBase --------------------------------------------------------------

// client!jm.<init> (I[B)V
AnimBase::AnimBase(jint id, jvm::JArray<jbyte> bytes) {
    this->id = id;
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
    this->transforms = buffer->g1();
    this->bones = jvm::JArray<jvm::JArray<jint> >(this->transforms);
    this->types = jvm::JArray<jint>(this->transforms);
    this->shadow = jvm::JArray<jboolean>(this->transforms);
    this->parts = jvm::JArray<jint>(this->transforms);
    jint i = 0;
    for (i = 0; i < this->transforms; i++) {
        this->types[i] = buffer->g1();
    }
    for (i = 0; i < this->transforms; i++) {
        this->shadow[i] = buffer->g1() == 1;
    }
    for (i = 0; i < this->transforms; i++) {
        this->parts[i] = buffer->g2();
    }
    for (i = 0; i < this->transforms; i++) {
        this->bones[i] = jvm::JArray<jint>(buffer->g1());
    }
    for (i = 0; i < this->transforms; i++) {
        for (jint j = 0; j < this->bones[i].length(); j++) {
            this->bones[i][j] = buffer->g1();
        }
    }
}

AnimBase::~AnimBase() {
}


} // namespace rt4
