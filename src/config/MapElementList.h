#ifndef RT4_MAPELEMENTLIST_H
#define RT4_MAPELEMENTLIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Js5;

class MapElementList : public jvm::JObject {
public:
    int count{};
    JArray<Text> names;
    JArray<int16_t> coordY;
    JArray<int> colors;
    JArray<int8_t> flags;
    JArray<int16_t> coordX;

    explicit MapElementList(int count);
    virtual ~MapElementList();

    static Ref<MapElementList> create(Text name, Ref<Js5> archive);
    bool isTextLabel(int index);
    bool isMinimapLabelVisible(int index);
    int getLabelSize(int index);
    bool isVisible(int index);
};

} // namespace rt4

#endif
