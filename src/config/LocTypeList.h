#ifndef RT4_LOCTYPELIST_H
#define RT4_LOCTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class LocType;

class LocTypeList : public ConfigList<LocTypeList, LocType> {
public:
    static Ref<Js5> modelsArchive;

    static void init(const Ref<Js5>& locsJs5, const Ref<Js5>& modelsJs5);
    // Off on a free world, where members' things show and do less.
    static void setAllowMembers(bool allow);
    static void clear();
    static void clean();
    static void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 8;
    static Ref<LocType> create(int id);

    static bool allowMembers;
};

extern template class ConfigList<LocTypeList, LocType>;

} // namespace rt4

#endif
