// rt4/CursorTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/CursorTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/CursorType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- CursorTypeList --------------------------------------------------------

jvm::Ref<SoftLruHashTable> CursorTypeList::types;
jvm::Ref<SoftLruHashTable> CursorTypeList::sprites;
jvm::Ref<Js5> CursorTypeList::archive;
jvm::Ref<Js5> CursorTypeList::spritesArchive;

CursorTypeList::CursorTypeList() {
}

CursorTypeList::~CursorTypeList() {
}

// client!u.a (BLclient!ve;Lclient!ve;)V
void CursorTypeList::init(jvm::Ref<Js5> cursorArchive, jvm::Ref<Js5> spriteArchive) {
    CursorTypeList::archive = cursorArchive;
    CursorTypeList::spritesArchive = spriteArchive;
}

// client!qg.d (II)Lclient!ia;
jvm::Ref<CursorType> CursorTypeList::get(jint id) {
    jvm::Ref<CursorType> type = jvm::jcast<CursorType>(CursorTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<jbyte> data = CursorTypeList::archive->fetchFile(33, id);
    type = jvm::jnew<CursorType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data), id);
    }
    CursorTypeList::types->put(type, (jlong)id);
    return type;
}

// client!an.i (I)V
void CursorTypeList::clear() {
    CursorTypeList::types->clear();
    CursorTypeList::sprites->clear();
}

// client!c.d (II)V
void CursorTypeList::clean() {
    CursorTypeList::types->clean(5);
    CursorTypeList::sprites->clean(5);
}

// client!ca.a (Z)V
void CursorTypeList::removeSoft() {
    CursorTypeList::types->removeSoft();
    CursorTypeList::sprites->removeSoft();
}

// static initializers, in Java's textual order
void CursorTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    sprites = jvm::jnew<SoftLruHashTable>(2);
}


} // namespace rt4
