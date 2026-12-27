#ifndef RT4_FLOTYPELIST_H
#define RT4_FLOTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class FloType;

class FloTypeList : public ConfigList<FloTypeList, FloType> {
public:
    int waterOverlayId = 0;
    int capacity = 0;

    void init(Js5& js5);

private:
    friend class ConfigList;
    static constexpr int GROUP = 4;
    Ref<FloType> create(int id);
};

extern template class ConfigList<FloTypeList, FloType>;

} // namespace rt4

#endif
