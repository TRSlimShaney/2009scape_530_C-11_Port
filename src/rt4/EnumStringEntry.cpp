#include "rt4/EnumStringEntry.h"

#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

EnumStringEntry::EnumStringEntry(Ref<JagString> value, int unused) {
    this->value = value;
}

EnumStringEntry::~EnumStringEntry() {
}

} // namespace rt4
