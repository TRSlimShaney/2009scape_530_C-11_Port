#ifndef RT4_NPCTYPELIST_H
#define RT4_NPCTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

class Model;
class NpcType;

class NpcTypeList : public ConfigList<NpcTypeList, NpcType> {
public:
    static ObjectCache<Ref<Model>> models;
    static ObjectCache<Ref<Model>> headModels;
    static Ref<Js5> modelsArchive;

    static void init(const Ref<Js5>& modelsJs5, const Ref<Js5>& npcJs5);
    static void clear();
    static void clean();
    static void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 7;
};

extern template class ConfigList<NpcTypeList, NpcType>;

} // namespace rt4

#endif
