#include "config/MapElementList.h"

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

MapElementList::MapElementList(int count) {
    this->count = count;
    names = Array<Text>(this->count);
    coordY = Array<int16_t>(this->count);
    colors = Array<int>(this->count);
    flags = Array<int8_t>(this->count);
    coordX = Array<int16_t>(this->count);
}

MapElementList::~MapElementList() = default;

Ref<MapElementList> MapElementList::create(Text name, Ref<Js5> archive) {
    int groupId = archive->getGroupId(name);
    if (groupId == -1) {
        return makeRef<MapElementList>(0);
    }
    Array<int> fileIds = archive->getFileIds(groupId);
    Ref<MapElementList> list = makeRef<MapElementList>(fileIds.length());
    for (int i = 0; i < list->count; i++) {
        Ref<Buffer> buf = makeRef<Buffer>(archive->fetchFile(groupId, fileIds[i]));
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
