#ifndef RT4_LOCTYPELIST_H
#define RT4_LOCTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class LocType;

class LocTypeList : public ConfigList<LocTypeList, LocType> {
    Client& client_;


public:
    explicit LocTypeList(Client& client);

    Borrowed<Js5> modelsArchive;

    void init(Js5& locsJs5, Js5& modelsJs5);
    // Off on a free world, where members' things show and do less.
    void setAllowMembers(bool allow);
    void keepSource(int id) { fetch(id); }  // not in the original: for the pack of a place (PlaceFiles), which gets it by that
    int version = 0;  // not in the original: another after a clear(), when what was read of them may no longer be so
    void clear();
    void clean();
    void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 8;
    void prepare(LocType& loc);
    Ref<LocType> create(int id);

    bool allowMembers = false;
};

extern template class ConfigList<LocTypeList, LocType>;

} // namespace rt4

#endif
