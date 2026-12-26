#ifndef RT4_FIND_H
#define RT4_FIND_H

#include "core/Text.h"

namespace rt4 {

// Looks for things by a part of their name. They come out in order of name.
class Find {
public:
    // How many there are, or -1 for too many
    static int items(const Text& part, bool isForSale);          // isForSale: only those the Grand Exchange has
    static int phrases(const Text& part, bool isOfSecondList);  // of quick chat

    static int next();  // the next one's id, or -1
    static void restart();
};

} // namespace rt4

#endif
