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

jvm::Ref<SoftLruHashTable> SeqTypeList::types;
jvm::Ref<SoftLruHashTable> SeqTypeList::animFramesets;
jvm::Ref<Js5> SeqTypeList::archive;
jvm::Ref<Js5> SeqTypeList::basesArchive;
jvm::Ref<Js5> SeqTypeList::animsArchive;

SeqTypeList::SeqTypeList() {
}

SeqTypeList::~SeqTypeList() {
}

jvm::Ref<SeqType> SeqTypeList::get(int id) {
    jvm::Ref<SeqType> sequence = jvm::jcast<SeqType>(types->get((int64_t)id));
    if (sequence != nullptr) {
        return sequence;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    sequence = jvm::jnew<SeqType>();
    sequence->id = id;
    if (data != nullptr) {
        sequence->decode(jvm::jnew<Buffer>(data));
    }
    sequence->postDecode();
    types->put(sequence, (int64_t)id);
    return sequence;
}

int SeqTypeList::getGroupId(int id) {
    return jvm::iushr(id, 7);
}

int SeqTypeList::getFileId(int id) {
    return id & 0x7F;
}

void SeqTypeList::init(jvm::Ref<Js5> basesJs5, jvm::Ref<Js5> seqJs5, jvm::Ref<Js5> animsJs5) {
    archive = seqJs5;
    basesArchive = basesJs5;
    animsArchive = animsJs5;
}

void SeqTypeList::clear() {
    types->clear();
    animFramesets->clear();
}

void SeqTypeList::removeSoft() {
    types->removeSoft();
    animFramesets->removeSoft();
}

void SeqTypeList::clean() {
    types->clean(5);
    animFramesets->clean(5);
}

jvm::Ref<AnimFrameset> SeqTypeList::getAnimFrameset(int id) {
    jvm::Ref<AnimFrameset> frameset = jvm::jcast<AnimFrameset>(animFramesets->get((int64_t)id));
    if (frameset != nullptr) {
        return frameset;
    }
    frameset = AnimFrameset::create(animsArchive, basesArchive, id);
    if (frameset != nullptr) {
        animFramesets->put(frameset, (int64_t)id);
    }
    return frameset;
}

// static initializers, in Java's textual order
void SeqTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    animFramesets = jvm::jnew<SoftLruHashTable>(100);
}

} // namespace rt4
