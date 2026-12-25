#ifndef RT4_FIND_H
#define RT4_FIND_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Find {
public:
    static Array<int16_t> results;
    static int size;
    static int index;

    static void findQuickChatPhrases(bool useArchive2, Text query);
    static void search(bool stockMarketOnly, Text query);
    static void sortResults(Array<Text> names, Array<int16_t> ids);
    static void quicksort(Array<int16_t> ids, int right, Array<Text> names, int left);
};

} // namespace rt4

#endif
