// rt4/ObjTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ObjTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocalizedText.h"
#include "rt4/ObjType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareFont.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ObjTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> ObjTypeList::types;
jvm::Ref<SoftLruHashTable> ObjTypeList::models;
jvm::Ref<SoftLruHashTable> ObjTypeList::objectSpriteCache;
jboolean ObjTypeList::allowMembers;
jvm::Ref<Js5> ObjTypeList::modelsArchive;
jvm::Ref<SoftwareFont> ObjTypeList::font;
jvm::JArray<jvm::Ref<JagString> > ObjTypeList::defaultOps;
jvm::JArray<jvm::Ref<JagString> > ObjTypeList::defaultIops;
jint ObjTypeList::capacity;
jvm::Ref<Js5> ObjTypeList::archive;

ObjTypeList::ObjTypeList() {
}

ObjTypeList::~ObjTypeList() {
}

// client!th.a (ZBLclient!ve;Lclient!dd;Lclient!ve;)V
void ObjTypeList::init(jvm::Ref<Js5> objArchive, jvm::Ref<SoftwareFont> softwareFont, jvm::Ref<Js5> modelsJs5) {
    ObjTypeList::allowMembers = true;
    ObjTypeList::modelsArchive = modelsJs5;
    ObjTypeList::archive = objArchive;
    jint lastGroup = ObjTypeList::archive->capacity() - 1;
    ObjTypeList::capacity = ObjTypeList::archive->getGroupCapacity(lastGroup) + lastGroup * 256;
    ObjTypeList::defaultIops = jvm::JArray<jvm::Ref<JagString> >{nullptr, nullptr, nullptr, nullptr, LocalizedText::DROP};
    ObjTypeList::defaultOps = jvm::JArray<jvm::Ref<JagString> >{nullptr, nullptr, LocalizedText::TAKE, nullptr, nullptr};
    ObjTypeList::font = softwareFont;
}

// client!fk.a (IB)Lclient!h;
jvm::Ref<ObjType> ObjTypeList::get(jint id) {
    jvm::Ref<ObjType> obj = jvm::jcast<ObjType>(ObjTypeList::types->get((jlong)id));
    if (obj != nullptr) {
        return obj;
    }
    jvm::JArray<jbyte> data = ObjTypeList::archive->fetchFile(ObjTypeList::getGroupId(id), ObjTypeList::getFileId(id));
    obj = jvm::jnew<ObjType>();
    obj->id = id;
    if (data != nullptr) {
        obj->decode(jvm::jnew<Buffer>(data));
    }
    obj->postDecode();
    if (obj->certtemplate != -1) {
        [&]() { jvm::Ref<ObjType> seq1 = ObjTypeList::get(obj->certlink); obj->generateCertificate(seq1, ObjTypeList::get(obj->certtemplate)); }();
    }
    if (obj->lentTemplate != -1) {
        [&]() { jvm::Ref<ObjType> seq2 = ObjTypeList::get(obj->lentLink); obj->generateLent(seq2, ObjTypeList::get(obj->lentTemplate)); }();
    }
    if (!ObjTypeList::allowMembers && obj->members) {
        obj->name = LocalizedText::MEMBERS_OBJECT;
        obj->team = 0;
        obj->iops = ObjTypeList::defaultIops;
        obj->stockMarket = false;
        obj->ops = ObjTypeList::defaultOps;
    }
    ObjTypeList::types->put(obj, (jlong)id);
    return obj;
}

// client!i.r (I)V
void ObjTypeList::removeSoft() {
    ObjTypeList::types->removeSoft();
    ObjTypeList::models->removeSoft();
    ObjTypeList::objectSpriteCache->removeSoft();
}

// client!ob.a (B)V
void ObjTypeList::clear() {
    ObjTypeList::types->clear();
    ObjTypeList::models->clear();
    ObjTypeList::objectSpriteCache->clear();
}

// client!pf.c (II)V
void ObjTypeList::clean() {
    ObjTypeList::types->clean(5);
    ObjTypeList::models->clean(5);
    ObjTypeList::objectSpriteCache->clean(5);
}

// client!al.a (ZI)V
void ObjTypeList::setAllowMembers(jboolean allow) {
    if (allow != ObjTypeList::allowMembers) {
        ObjTypeList::allowMembers = allow;
        ObjTypeList::clear();
    }
}

// client!rc.a (Z)V
void ObjTypeList::clearModels() {
    ObjTypeList::models->clear();
}

// client!wa.e (B)V
void ObjTypeList::clearSprites() {
    ObjTypeList::objectSpriteCache->clear();
}

// client!ub.a (IB)I
jint ObjTypeList::getFileId(jint id) {
    return id & 0xFF;
}

// client!bh.a (IB)I
jint ObjTypeList::getGroupId(jint id) {
    return jvm::iushr(id, 8);
}

// static initializers, in Java's textual order
void ObjTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    models = jvm::jnew<SoftLruHashTable>(50);
    objectSpriteCache = jvm::jnew<SoftLruHashTable>(100);
}


} // namespace rt4
