#ifndef RT4_STRUCTTYPELIST_H
#define RT4_STRUCTTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class StructType;

class StructTypeList : public ConfigList<StructTypeList, StructType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 26;
};

extern template class ConfigList<StructTypeList, StructType>;

} // namespace rt4

#endif
