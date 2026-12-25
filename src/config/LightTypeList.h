#ifndef RT4_LIGHTTYPELIST_H
#define RT4_LIGHTTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Js5;
class LightType;

class LightTypeList {
public:
    static ObjectCache<Ref<LightType>> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> js5);
    static Ref<LightType> get(int id);
    static void clean();
    static void clear();
    static void removeOld();
};

} // namespace rt4

#endif
