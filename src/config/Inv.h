#ifndef RT4_INV_H
#define RT4_INV_H

#include <memory>

#include "config/UpdateLog.h"

namespace rt4 {

class Client;

// What is in the containers that the server has told about, by their number: the items carried, those worn, the
// bank... A place of one has an item's number, or -1, and how many of them there are.
class Inv {
    Client& client_;

public:
    explicit Inv(Client& client);
    ~Inv();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Inv.cpp knows

    UpdateLog updates;

    void set(int inv, int slot, int obj, int count);
    void empty(int inv);
    void remove(int inv);
    void clear();  // forgets them all

    int getItemType(int inv, int slot);  // -1 without one
    int getItemCount(int inv, int slot);
    int getSlotTotal(int inv, int obj);  // how many of that item in all places
    int getFreeSpace(int inv);
    int getTotalParam(bool multiplyByStack, int inv, int param);  // the sum of a parameter of the items
};

} // namespace rt4

#endif
