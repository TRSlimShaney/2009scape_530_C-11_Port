// rt4/MapElementList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MapElementList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MapElementList --------------------------------------------------------

// client!se.<init> (I)V
MapElementList::MapElementList(jint count) {
    this->count = count;
    this->names = jvm::JArray<jvm::Ref<JagString> >(this->count);
    this->coordY = jvm::JArray<jshort>(this->count);
    this->colors = jvm::JArray<jint>(this->count);
    this->flags = jvm::JArray<jbyte>(this->count);
    this->coordX = jvm::JArray<jshort>(this->count);
}

MapElementList::~MapElementList() {
}

// client!la.a (ILclient!na;Lclient!ve;)Lclient!se;
jvm::Ref<MapElementList> MapElementList::create(jvm::Ref<JagString> name, jvm::Ref<Js5> archive) {
    jint groupId = archive->getGroupId(name);
    if (groupId == -1) {
        return jvm::jnew<MapElementList>(0);
    }
    jvm::JArray<jint> fileIds = archive->getFileIds(groupId);
    jvm::Ref<MapElementList> list = jvm::jnew<MapElementList>(fileIds.length());
    for (jint i = 0; i < list->count; i++) {
        jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(archive->fetchFile(groupId, fileIds[i]));
        list->names[i] = buf->gjstr();
        list->flags[i] = buf->g1b();
        list->coordX[i] = (jshort)buf->g2();
        list->coordY[i] = (jshort)buf->g2();
        list->colors[i] = buf->g4();
    }
    return list;
}

// client!se.a (IB)Z
jboolean MapElementList::isTextLabel(jint index) {
    return (this->flags[index] & 0x8) != 0;
}

// client!se.a (II)Z
jboolean MapElementList::isMinimapLabelVisible(jint index) {
    return (this->flags[index] & 0x4) != 0;
}

// client!se.b (II)I
jint MapElementList::getLabelSize(jint index) {
    return this->flags[index] & 0x3;
}

// client!se.c (II)Z
jboolean MapElementList::isVisible(jint index) {
    return (this->flags[index] & 0x10) == 0;
}


} // namespace rt4
