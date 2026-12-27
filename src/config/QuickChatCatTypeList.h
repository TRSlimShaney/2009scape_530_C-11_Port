#ifndef RT4_QUICKCHATCATTYPELIST_H
#define RT4_QUICKCHATCATTYPELIST_H

#include <cstdint>

#include "config/ConfigList.h"
#include "core/Array.h"

namespace rt4 {

class QuickChatCatType;

class QuickChatCatTypeList : public ConfigList<QuickChatCatTypeList, QuickChatCatType> {
public:
    void init(Js5& quickChatArchive2, Js5& quickChatArchive1);

private:
    friend class ConfigList;
    static constexpr int GROUP = 0;
    Array<int8_t> fetch(int id);

    Borrowed<Js5> archive2;  // holds the numbers from 32768
};

extern template class ConfigList<QuickChatCatTypeList, QuickChatCatType>;

} // namespace rt4

#endif
