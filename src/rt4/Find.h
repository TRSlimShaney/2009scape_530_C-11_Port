#ifndef RT4_FIND_H
#define RT4_FIND_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Find : public jvm::JObject {
public:
    static jvm::JArray<int16_t> results;
    static int size;
    static int index;

    Find();
    virtual ~Find();

    static void findQuickChatPhrases(bool useArchive2, jvm::Ref<JagString> query);
    static void search(bool stockMarketOnly, jvm::Ref<JagString> query);
    static void sortResults(jvm::JArray<jvm::Ref<JagString> > names, jvm::JArray<int16_t> ids);
    static void quicksort(jvm::JArray<int16_t> ids, int right, jvm::JArray<jvm::Ref<JagString> > names, int left);
};

} // namespace rt4

#endif
