#ifndef RT4_INV_H
#define RT4_INV_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

template <typename T> class HashTable;
class JagString;
class Sprite;

class Inv : public Node {
public:
    static JArray<int> updatedInventories;
    static Ref<JagString> COL_WHITE;
    static Ref<JagString> COL_GREEN;
    static Ref<JagString> COL_YELLOW;
    static Ref<JagString> COL_END;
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
    static Ref<JagString> formatObjAmount(int amount);
    static void clearContainer(int invId);

    static void clinit();
};

} // namespace rt4

#endif
