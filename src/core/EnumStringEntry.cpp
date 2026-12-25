#include "core/EnumStringEntry.h"

#include "core/Text.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

EnumStringEntry::EnumStringEntry(Text value, int unused) {
    this->value = value;
}

EnumStringEntry::~EnumStringEntry() = default;

} // namespace rt4
