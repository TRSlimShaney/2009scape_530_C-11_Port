#include "core/EnumStringEntry.h"

#include "core/JagString.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

EnumStringEntry::EnumStringEntry(Ref<JagString> value, int unused) {
    this->value = value;
}

EnumStringEntry::~EnumStringEntry() = default;

} // namespace rt4
