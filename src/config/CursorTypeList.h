#ifndef RT4_CURSORTYPELIST_H
#define RT4_CURSORTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"
#include "graphics/SoftwareSprite.h"

namespace rt4 {

class CursorType;

class CursorTypeList : public ConfigList<CursorTypeList, CursorType> {
public:
    ObjectCache<Ref<SoftwareSprite>> sprites{2};
    Borrowed<Js5> spritesArchive;

    void init(Js5& cursorArchive, Js5& spriteArchive);
    void clear();
    void clean();
    void removeOld();

private:
    friend class ConfigList;
    static constexpr int GROUP = 33;
};

extern template class ConfigList<CursorTypeList, CursorType>;

} // namespace rt4

#endif
