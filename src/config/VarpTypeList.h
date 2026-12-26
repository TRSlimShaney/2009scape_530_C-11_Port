#ifndef RT4_VARPTYPELIST_H
#define RT4_VARPTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class VarpType;

class VarpTypeList : public ConfigList<VarpTypeList, VarpType> {
public:
    static int count;

    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 16;
};

extern template class ConfigList<VarpTypeList, VarpType>;

} // namespace rt4

#endif
