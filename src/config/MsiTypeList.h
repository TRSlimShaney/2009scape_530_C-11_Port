#ifndef RT4_MSITYPELIST_H
#define RT4_MSITYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"
#include "graphics/SoftwareIndexedSprite.h"

namespace rt4 {

class MsiType;

class MsiTypeList : public ConfigList<MsiTypeList, MsiType> {
public:
    ObjectCache<Ref<SoftwareIndexedSprite>> sprites{64};
    Borrowed<Js5> spritesArchive;
    // How far the map scenery's colours are off this time, a little different at every start.
    int blueDelta = 0;
    int greenDelta = 0;
    int redDelta = 0;

    void init(Js5& js5, Js5& spriteJs5);
    void clear();
    void clean();
    void removeOld();

private:
    friend class ConfigList;
    static constexpr int GROUP = 34;
};

extern template class ConfigList<MsiTypeList, MsiType>;

} // namespace rt4

#endif
