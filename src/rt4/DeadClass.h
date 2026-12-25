#ifndef RT4_DEADCLASS_H
#define RT4_DEADCLASS_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class LruHashTable;

class DeadClass : public jvm::JObject {
public:
    static Ref<LruHashTable> cache;
    static Ref<JagString> DISCARD_TEXT;
    static Ref<JagString> LOADED_WORLD_LIST_TEXT;
    static double yawAccel;
    static bool unknownDeadBoolean;

    DeadClass();
    virtual ~DeadClass();

    static void clinit();
};

} // namespace rt4

#endif
