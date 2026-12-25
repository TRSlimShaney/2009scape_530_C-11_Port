#include "rt4/DeadClass.h"

#include "rt4/JagString.h"
#include "rt4/LruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<LruHashTable> DeadClass::cache;
jvm::Ref<JagString> DeadClass::DISCARD_TEXT;
jvm::Ref<JagString> DeadClass::LOADED_WORLD_LIST_TEXT;
double DeadClass::yawAccel = 0.0;
bool DeadClass::unknownDeadBoolean;

DeadClass::DeadClass() {
}

DeadClass::~DeadClass() {
}

// static initializers, in Java's textual order
void DeadClass::clinit() {
    cache = jvm::jnew<LruHashTable>(4);
    DISCARD_TEXT = JagString::parse(jvm::String("Discard"));
    LOADED_WORLD_LIST_TEXT = JagString::parse(jvm::String("Loaded world list data"));
}

} // namespace rt4
