// rt4/Js5ResourceProvider.java -> C++11. Hand-ported.
#include "rt4/Js5ResourceProvider.h"

#include "rt4/Js5Index.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Js5ResourceProvider ---------------------------------------------------

// client!v.<init> ()V
Js5ResourceProvider::Js5ResourceProvider() {
}

Js5ResourceProvider::~Js5ResourceProvider() {
}


} // namespace rt4
