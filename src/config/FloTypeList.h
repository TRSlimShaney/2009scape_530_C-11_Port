#ifndef RT4_FLOTYPELIST_H
#define RT4_FLOTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class FloType;

class FloTypeList : public ConfigList<FloTypeList, FloType> {
public:
    static int capacity;

    static void init(const Ref<Js5>& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 4;
};

extern template class ConfigList<FloTypeList, FloType>;

} // namespace rt4

#endif
