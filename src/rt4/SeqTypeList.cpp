#include "rt4/SeqTypeList.h"

#include "rt4/AnimFrameset.h"
#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SeqType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> SeqTypeList::types;
Ref<SoftLruHashTable> SeqTypeList::animFramesets;
Ref<Js5> SeqTypeList::archive;
Ref<Js5> SeqTypeList::basesArchive;
Ref<Js5> SeqTypeList::animsArchive;

SeqTypeList::SeqTypeList() {
}

SeqTypeList::~SeqTypeList() {
}

Ref<SeqType> SeqTypeList::get(int id) {
    Ref<SeqType> sequence = jcast<SeqType>(types->get((int64_t)id));
    if (sequence != nullptr) {
        return sequence;
    }
    JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    sequence = jnew<SeqType>();
    sequence->id = id;
    if (data != nullptr) {
        sequence->decode(jnew<Buffer>(data));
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

void SeqTypeList::init(Ref<Js5> basesJs5, Ref<Js5> seqJs5, Ref<Js5> animsJs5) {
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

Ref<AnimFrameset> SeqTypeList::getAnimFrameset(int id) {
    Ref<AnimFrameset> frameset = jcast<AnimFrameset>(animFramesets->get((int64_t)id));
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
    types = jnew<SoftLruHashTable>(64);
    animFramesets = jnew<SoftLruHashTable>(100);
}

} // namespace rt4
