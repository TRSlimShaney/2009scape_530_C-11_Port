#ifndef RT4_QUICKCHATPHRASETYPELIST_H
#define RT4_QUICKCHATPHRASETYPELIST_H

#include <cstdint>

#include "config/ConfigList.h"
#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class QuickChatPhraseType;

// There are two archives with phrases and menus: the numbers of the second begin at 32768.
class QuickChatPhraseTypeList : public ConfigList<QuickChatPhraseTypeList, QuickChatPhraseType> {
public:
    static int archive1PhraseCount;
    static int archive2PhraseCount;

    static void init(const Ref<Js5>& js5Archive2, const Ref<Js5>& js5Archive1);
    // Entries name others of their own archive by number: here from the start of it, afterwards as everywhere.
    static void toArchiveOf(int id, ArrayView<int> numbers);

private:
    friend class ConfigList;
    static constexpr int GROUP = 1;
    static Array<int8_t> fetch(int id);

    static Ref<Js5> archive2;
};

extern template class ConfigList<QuickChatPhraseTypeList, QuickChatPhraseType>;

} // namespace rt4

#endif
