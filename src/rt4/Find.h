#ifndef RT4_FIND_H
#define RT4_FIND_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Find : public jvm::JObject {
public:
    static JArray<int16_t> results;
    static int size;
    static int index;

    Find();
    virtual ~Find();

    static void findQuickChatPhrases(bool useArchive2, Ref<JagString> query);
    static void search(bool stockMarketOnly, Ref<JagString> query);
    static void sortResults(JArray<Ref<JagString>> names, JArray<int16_t> ids);
    static void quicksort(JArray<int16_t> ids, int right, JArray<Ref<JagString>> names, int left);
};

} // namespace rt4

#endif
