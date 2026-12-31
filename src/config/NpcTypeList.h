#ifndef RT4_NPCTYPELIST_H
#define RT4_NPCTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"
#include "graphics/Model.h"

namespace rt4 {

class NpcType;

class NpcTypeList : public ConfigList<NpcTypeList, NpcType> {
public:
    ObjectCache<Ref<Model>> models{50};
    ObjectCache<Ref<Model>> headModels{5};
    bool hasAnimationFailed = false;  // the last one asked for
    Borrowed<Js5> modelsArchive;

    void init(Js5& modelsJs5, Js5& npcJs5);
    void clear();
    void clean();
    void removeOld();
    void removeUnused();  // the models; see ObjectCache

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 7;
};

extern template class ConfigList<NpcTypeList, NpcType>;

} // namespace rt4

#endif
