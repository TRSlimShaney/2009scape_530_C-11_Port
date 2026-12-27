#ifndef RT4_SPOTANIMTYPELIST_H
#define RT4_SPOTANIMTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class Model;
class SpotAnimType;

class SpotAnimTypeList : public ConfigList<SpotAnimTypeList, SpotAnimType> {
public:
    ObjectCache<Ref<Model>> models{30};
    Borrowed<Js5> modelsArchive;

    void init(Js5& modelsJs5, Js5& spotAnimJs5);
    void clear();
    void clean();
    void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 8;
};

extern template class ConfigList<SpotAnimTypeList, SpotAnimType>;

} // namespace rt4

#endif
