#include "config/Js5QuickChatCommandDecoder.h"

#include "config/EnumType.h"
#include "config/EnumTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/QuickChatCommandDecoder.h"
#include "core/JagString.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<JagString> Js5QuickChatCommandDecoder::decode(int command, JArray<int> params, int64_t value) {
    if (command == 0) {
        Ref<EnumType> type = EnumTypeList::get(params[0]);
        return type->getString((int)value);
    } else if ((command == 1) || (command == 10)) {
        Ref<ObjType> type = ObjTypeList::get((int)value);
        return type->name;
    } else if ((command == 6) || (command == 7) || (command == 11)) {
        return EnumTypeList::get(params[0])->getString((int)value);
    } else {
        return nullptr;
    }
}

} // namespace rt4
