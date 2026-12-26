#ifndef RT4_BASTYPELIST_H
#define RT4_BASTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class BasType;

class BasTypeList : public ConfigList<BasTypeList, BasType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 32;
};

extern template class ConfigList<BasTypeList, BasType>;

} // namespace rt4

#endif
