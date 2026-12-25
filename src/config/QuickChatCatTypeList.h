#ifndef RT4_QUICKCHATCATTYPELIST_H
#define RT4_QUICKCHATCATTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
template <typename T> class LruHashTable;
class QuickChatCatType;

class QuickChatCatTypeList {
public:
    static Ref<LruHashTable<QuickChatCatType>> types;
    static Ref<Js5> archive1;
    static Ref<Js5> archive2;

    static void init(Ref<Js5> quickChatArchive2, Ref<Js5> quickChatArchive1);
    static Ref<QuickChatCatType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
