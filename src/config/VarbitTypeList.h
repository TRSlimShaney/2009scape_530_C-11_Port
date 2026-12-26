#ifndef RT4_VARBITTYPELIST_H
#define RT4_VARBITTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class VarbitType;

class VarbitTypeList : public ConfigList<VarbitTypeList, VarbitType> {
public:
    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 10;
};

extern template class ConfigList<VarbitTypeList, VarbitType>;

} // namespace rt4

#endif
