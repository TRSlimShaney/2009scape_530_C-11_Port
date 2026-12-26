#ifndef RT4_PARAMTYPELIST_H
#define RT4_PARAMTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class ParamType;

class ParamTypeList : public ConfigList<ParamTypeList, ParamType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 11;
};

extern template class ConfigList<ParamTypeList, ParamType>;

} // namespace rt4

#endif
