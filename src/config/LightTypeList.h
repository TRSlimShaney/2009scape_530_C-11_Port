#ifndef RT4_LIGHTTYPELIST_H
#define RT4_LIGHTTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class LightType;

class LightTypeList : public ConfigList<LightTypeList, LightType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 31;
};

extern template class ConfigList<LightTypeList, LightType>;

} // namespace rt4

#endif
