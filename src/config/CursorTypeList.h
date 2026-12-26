#ifndef RT4_CURSORTYPELIST_H
#define RT4_CURSORTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class CursorType;
class SoftwareSprite;

class CursorTypeList : public ConfigList<CursorTypeList, CursorType> {
public:
    static ObjectCache<Ref<SoftwareSprite>> sprites;
    static Borrowed<Js5> spritesArchive;

    static void init(Js5& cursorArchive, Js5& spriteArchive);
    static void clear();
    static void clean();
    static void removeOld();

private:
    friend class ConfigList;
    static constexpr int GROUP = 33;
};

extern template class ConfigList<CursorTypeList, CursorType>;

} // namespace rt4

#endif
