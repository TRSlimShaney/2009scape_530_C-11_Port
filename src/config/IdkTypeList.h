#ifndef RT4_IDKTYPELIST_H
#define RT4_IDKTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class IdkType;

class IdkTypeList : public ConfigList<IdkTypeList, IdkType> {
public:
    static Ref<Js5> modelsArchive;
    static int count;

    static void init(const Ref<Js5>& modelsJs5, const Ref<Js5>& idkJs5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 3;
};

extern template class ConfigList<IdkTypeList, IdkType>;

} // namespace rt4

#endif
