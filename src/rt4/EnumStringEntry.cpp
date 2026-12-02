// rt4/EnumStringEntry.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/EnumStringEntry.h"

#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- EnumStringEntry -------------------------------------------------------

// client!hb.<init> (Lclient!na;I)V
EnumStringEntry::EnumStringEntry(jvm::Ref<JagString> value, jint unused) {
    this->value = value;
}

EnumStringEntry::~EnumStringEntry() {
}


} // namespace rt4
