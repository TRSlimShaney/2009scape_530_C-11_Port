#ifndef RT4_FLUTYPELIST_H
#define RT4_FLUTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class FluType;

class FluTypeList : public ConfigList<FluTypeList, FluType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 1;
};

extern template class ConfigList<FluTypeList, FluType>;

} // namespace rt4

#endif
