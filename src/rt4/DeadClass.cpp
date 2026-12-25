#include "rt4/DeadClass.h"

#include "rt4/JagString.h"
#include "rt4/LruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable> DeadClass::cache;
Ref<JagString> DeadClass::DISCARD_TEXT;
Ref<JagString> DeadClass::LOADED_WORLD_LIST_TEXT;
double DeadClass::yawAccel = 0.0;
bool DeadClass::unknownDeadBoolean;

DeadClass::DeadClass() {
}

DeadClass::~DeadClass() {
}

// static initializers, in Java's textual order
void DeadClass::clinit() {
    cache = jnew<LruHashTable>(4);
    DISCARD_TEXT = JagString::parse(jvm::String("Discard"));
    LOADED_WORLD_LIST_TEXT = JagString::parse(jvm::String("Loaded world list data"));
}

} // namespace rt4
