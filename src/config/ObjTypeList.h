#ifndef RT4_OBJTYPELIST_H
#define RT4_OBJTYPELIST_H

#include "config/ConfigList.h"
#include "core/Text.h"
#include "core/UniqueArray.h"
#include "graphics/Model.h"
#include "graphics/Sprite.h"

namespace rt4 {

class ObjType;
class SoftwareFont;

class ObjTypeList : public ConfigList<ObjTypeList, ObjType> {
public:
    ObjectCache<Ref<Model>> models{50};
    ObjectCache<Ref<Sprite>> objectSpriteCache{100};
    Borrowed<Js5> modelsArchive;
    Ref<SoftwareFont> font;
    int capacity = 0;

    void init(Js5& objArchive, const Ref<SoftwareFont>& softwareFont, Js5& modelsJs5);
    // Off on a free world, where members' things show and do less.
    void setAllowMembers(bool allow);
    void clear();
    void clean();
    void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 8;
    static constexpr int CACHE_SIZE = 256;  // 64 in the original: a crowd wears more kinds, which were read again for each new body
    Ref<ObjType> create(int id);

    bool allowMembers = false;
    UniqueArray<Text> defaultOps;
    UniqueArray<Text> defaultIops;
    int depth = 0;  // of the items that are being made, for one another
};

extern template class ConfigList<ObjTypeList, ObjType>;

} // namespace rt4

#endif
