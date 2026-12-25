#ifndef RT4_QUICKCHATCATTYPELIST_H
#define RT4_QUICKCHATCATTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class LruHashTable;
class QuickChatCatType;

class QuickChatCatTypeList : public jvm::JObject {
public:
    static Ref<LruHashTable> types;
    static Ref<Js5> archive1;
    static Ref<Js5> archive2;

    QuickChatCatTypeList();
    virtual ~QuickChatCatTypeList();

    static void init(Ref<Js5> quickChatArchive2, Ref<Js5> quickChatArchive1);
    static Ref<QuickChatCatType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
