#ifndef RT4_MAPELEMENTLIST_H
#define RT4_MAPELEMENTLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5;

class MapElementList : public jvm::JObject {
public:
    int count{};
    jvm::JArray<jvm::Ref<JagString> > names;
    jvm::JArray<int16_t> coordY;
    jvm::JArray<int> colors;
    jvm::JArray<int8_t> flags;
    jvm::JArray<int16_t> coordX;

    explicit MapElementList(int count);
    virtual ~MapElementList();

    static jvm::Ref<MapElementList> create(jvm::Ref<JagString> name, jvm::Ref<Js5> archive);
    bool isTextLabel(int index);
    bool isMinimapLabelVisible(int index);
    int getLabelSize(int index);
    bool isVisible(int index);
};

} // namespace rt4

#endif
