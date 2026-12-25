#include "rt4/MapElementList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MapElementList::MapElementList(int count) {
    this->count = count;
    names = jvm::JArray<jvm::Ref<JagString> >(this->count);
    coordY = jvm::JArray<int16_t>(this->count);
    colors = jvm::JArray<int>(this->count);
    flags = jvm::JArray<int8_t>(this->count);
    coordX = jvm::JArray<int16_t>(this->count);
}

MapElementList::~MapElementList() {
}

jvm::Ref<MapElementList> MapElementList::create(jvm::Ref<JagString> name, jvm::Ref<Js5> archive) {
    int groupId = archive->getGroupId(name);
    if (groupId == -1) {
        return jvm::jnew<MapElementList>(0);
    }
    jvm::JArray<int> fileIds = archive->getFileIds(groupId);
    jvm::Ref<MapElementList> list = jvm::jnew<MapElementList>(fileIds.length());
    for (int i = 0; i < list->count; i++) {
        jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(archive->fetchFile(groupId, fileIds[i]));
        list->names[i] = buf->gjstr();
        list->flags[i] = buf->g1b();
        list->coordX[i] = (int16_t)buf->g2();
        list->coordY[i] = (int16_t)buf->g2();
        list->colors[i] = buf->g4();
    }
    return list;
}

bool MapElementList::isTextLabel(int index) {
    return (flags[index] & 0x8) != 0;
}

bool MapElementList::isMinimapLabelVisible(int index) {
    return (flags[index] & 0x4) != 0;
}

int MapElementList::getLabelSize(int index) {
    return flags[index] & 0x3;
}

bool MapElementList::isVisible(int index) {
    return (flags[index] & 0x10) == 0;
}

} // namespace rt4
