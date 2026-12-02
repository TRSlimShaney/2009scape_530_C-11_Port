// rt4/ByteArrayNodeSecondary.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ByteArrayNodeSecondary.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ByteArrayNodeSecondary ------------------------------------------------

// client!hc.<init> ([B)V
ByteArrayNodeSecondary::ByteArrayNodeSecondary(jvm::JArray<jbyte> value) {
    this->value = value;
}

ByteArrayNodeSecondary::~ByteArrayNodeSecondary() {
}


} // namespace rt4
