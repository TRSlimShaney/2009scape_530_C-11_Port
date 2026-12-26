#ifndef RT4_ENUMTYPELIST_H
#define RT4_ENUMTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class EnumType;

class EnumTypeList : public ConfigList<EnumTypeList, EnumType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 8;
    static constexpr int CACHE_SIZE = 128;
    static Ref<EnumType> create(int id);
};

extern template class ConfigList<EnumTypeList, EnumType>;

} // namespace rt4

#endif
