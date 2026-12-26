#ifndef RT4_MSITYPELIST_H
#define RT4_MSITYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class MsiType;
class SoftwareIndexedSprite;

class MsiTypeList : public ConfigList<MsiTypeList, MsiType> {
public:
    static ObjectCache<Ref<SoftwareIndexedSprite>> sprites;
    static Ref<Js5> spritesArchive;
    // How far the map scenery's colours are off this time, a little different at every start.
    static int blueDelta;
    static int greenDelta;
    static int redDelta;

    static void init(const Ref<Js5>& js5, const Ref<Js5>& spriteJs5);
    static void clear();
    static void clean();
    static void removeOld();

private:
    friend class ConfigList;
    static constexpr int GROUP = 34;
};

extern template class ConfigList<MsiTypeList, MsiType>;

} // namespace rt4

#endif
