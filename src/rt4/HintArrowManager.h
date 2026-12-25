#ifndef RT4_HINTARROWMANAGER_H
#define RT4_HINTARROWMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class Model;
class SoftLruHashTable;

class HintArrowManager : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> models;

    HintArrowManager();
    virtual ~HintArrowManager();

    static void clean();
    static void removeSoft();
    static void clear();
    static Ref<Model> getModel(int rotation, int y, int modelId, int x, Ref<Model> baseModel, int baseHeight);

    static void clinit();
};

} // namespace rt4

#endif
