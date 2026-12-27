#ifndef RT4_FIND_H
#define RT4_FIND_H

#include <memory>

#include "core/Text.h"

namespace rt4 {

class Client;

// Looks for things by a part of their name. They come out in order of name.
class Find {
    Client& client_;

public:
    explicit Find(Client& client);
    ~Find();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Find.cpp knows

    // How many there are, or -1 for too many
    int items(const Text& part, bool isForSale);          // isForSale: only those the Grand Exchange has
    int phrases(const Text& part, bool isOfSecondList);  // of quick chat

    int next();  // the next one's id, or -1
    void restart();
};

} // namespace rt4

#endif
