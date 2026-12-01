// rt4/SeqTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SeqTypeList.h"

#include "rt4/AnimFrameset.h"
#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SeqType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SeqTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> SeqTypeList::types;
jvm::Ref<SoftLruHashTable> SeqTypeList::animFramesets;
jvm::Ref<Js5> SeqTypeList::archive;
jvm::Ref<Js5> SeqTypeList::basesArchive;
jvm::Ref<Js5> SeqTypeList::animsArchive;

SeqTypeList::SeqTypeList() {
}

SeqTypeList::~SeqTypeList() {
}

// client!client.a (IB)Lclient!tk;
jvm::Ref<SeqType> SeqTypeList::get(jint id) {
    jvm::Ref<SeqType> sequence = jvm::jcast<SeqType>(SeqTypeList::types->get((jlong)id));
    if (sequence != nullptr) {
        return sequence;
    }
    jvm::JArray<jbyte> data = SeqTypeList::archive->fetchFile(SeqTypeList::getGroupId(id), SeqTypeList::getFileId(id));
    sequence = jvm::jnew<SeqType>();
    sequence->id = id;
    if (data != nullptr) {
        sequence->decode(jvm::jnew<Buffer>(data));
    }
    sequence->postDecode();
    SeqTypeList::types->put(sequence, (jlong)id);
    return sequence;
}

// client!s.a (II)I
jint SeqTypeList::getGroupId(jint id) {
    return jvm::iushr(id, 7);
}

// client!jd.a (II)I
jint SeqTypeList::getFileId(jint id) {
    return id & 0x7F;
}

// client!lb.a (Lclient!ve;Lclient!ve;ILclient!ve;)V
void SeqTypeList::init(jvm::Ref<Js5> basesJs5, jvm::Ref<Js5> seqJs5, jvm::Ref<Js5> animsJs5) {
    SeqTypeList::archive = seqJs5;
    SeqTypeList::basesArchive = basesJs5;
    SeqTypeList::animsArchive = animsJs5;
}

// client!an.a (Z)V
void SeqTypeList::clear() {
    SeqTypeList::types->clear();
    SeqTypeList::animFramesets->clear();
}

// client!sg.a (B)V
void SeqTypeList::removeSoft() {
    SeqTypeList::types->removeSoft();
    SeqTypeList::animFramesets->removeSoft();
}

// client!fl.a (IB)V
void SeqTypeList::clean() {
    SeqTypeList::types->clean(5);
    SeqTypeList::animFramesets->clean(5);
}

// client!fl.b (II)Lclient!cl;
jvm::Ref<AnimFrameset> SeqTypeList::getAnimFrameset(jint id) {
    jvm::Ref<AnimFrameset> frameset = jvm::jcast<AnimFrameset>(SeqTypeList::animFramesets->get((jlong)id));
    if (frameset != nullptr) {
        return frameset;
    }
    frameset = AnimFrameset::create(SeqTypeList::animsArchive, SeqTypeList::basesArchive, id);
    if (frameset != nullptr) {
        SeqTypeList::animFramesets->put(frameset, (jlong)id);
    }
    return frameset;
}

// static initializers, in Java's textual order
void SeqTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    animFramesets = jvm::jnew<SoftLruHashTable>(100);
}


} // namespace rt4
