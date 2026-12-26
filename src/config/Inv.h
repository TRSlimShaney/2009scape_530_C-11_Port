#ifndef RT4_INV_H
#define RT4_INV_H

#include "config/UpdateLog.h"

namespace rt4 {

// What is in the containers that the server has told about, by their number: the items carried, those worn, the
// bank... A place of one has an item's number, or -1, and how many of them there are.
class Inv {
public:
    static UpdateLog updates;

    static void set(int inv, int slot, int obj, int count);
    static void empty(int inv);
    static void remove(int inv);
    static void clear();  // forgets them all

    static int getItemType(int inv, int slot);  // -1 without one
    static int getItemCount(int inv, int slot);
    static int getSlotTotal(int inv, int obj);  // how many of that item in all places
    static int getFreeSpace(int inv);
    static int getTotalParam(bool multiplyByStack, int inv, int param);  // the sum of a parameter of the items
};

} // namespace rt4

#endif
