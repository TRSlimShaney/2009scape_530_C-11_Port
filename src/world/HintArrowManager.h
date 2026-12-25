#ifndef RT4_HINTARROWMANAGER_H
#define RT4_HINTARROWMANAGER_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Model;

class HintArrowManager {
public:
    static ObjectCache<Ref<Model>> models;

    static void clean();
    static void removeOld();
    static void clear();
    static Ref<Model> getModel(int rotation, int y, int modelId, int x, Ref<Model> baseModel, int baseHeight);
};

} // namespace rt4

#endif
