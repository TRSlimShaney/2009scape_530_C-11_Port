#ifndef RT4_INVTYPELIST_H
#define RT4_INVTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class InvType;

class InvTypeList : public ConfigList<InvTypeList, InvType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 5;
};

extern template class ConfigList<InvTypeList, InvType>;

} // namespace rt4

#endif
