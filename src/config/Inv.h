#ifndef RT4_INV_H
#define RT4_INV_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

template <typename T> class HashTable;
class Sprite;

class Inv : public Node {
public:
    static JArray<int> updatedInventories;
    static int updatedInventoriesWriterIndex;
    static Ref<HashTable<Inv>> objectContainerCache;
    JArray<int> objectIds;
    JArray<int> objectStackSizes;

    Inv();

    static int getFreeSpace(int invId);
    static int getTotalParam(bool multiplyByStack, int invId, int paramId);
    static int getSlotTotal(int invId, int objId);
    static int getItemCount(int invId, int slot);
    static int getItemType(int invId, int slot);
    static void delete_(int invId);
    static void clear();
    static void updateContainer(int objId, int slot, int count, int invId);
    static Ref<Sprite> getObjectSprite(int selected, int id, bool drawText, int count, int shadow);
    static Ref<Sprite> renderObjectSprite(int shadow, bool linked, int id, bool drawText, int state, int stack, bool cert);
    static Text formatObjAmount(int amount);
    static void clearContainer(int invId);

    static void clinit();
};

} // namespace rt4

#endif
