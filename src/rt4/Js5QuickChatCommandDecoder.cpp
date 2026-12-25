#include "rt4/Js5QuickChatCommandDecoder.h"

#include "rt4/EnumType.h"
#include "rt4/EnumTypeList.h"
#include "rt4/JagString.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/QuickChatCommandDecoder.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5QuickChatCommandDecoder::Js5QuickChatCommandDecoder() {
}

Js5QuickChatCommandDecoder::~Js5QuickChatCommandDecoder() {
}

jvm::Ref<JagString> Js5QuickChatCommandDecoder::decode(int command, jvm::JArray<int> params, int64_t value) {
    if (command == 0) {
        jvm::Ref<EnumType> type = EnumTypeList::get(params[0]);
        return type->getString((int)value);
    } else if ((command == 1) || (command == 10)) {
        jvm::Ref<ObjType> type = ObjTypeList::get((int)value);
        return type->name;
    } else if ((command == 6) || (command == 7) || (command == 11)) {
        return EnumTypeList::get(params[0])->getString((int)value);
    } else {
        return nullptr;
    }
}

} // namespace rt4
