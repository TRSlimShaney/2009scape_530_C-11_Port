// rt4/Bzip2DState.java -> C++11. Hand-ported.
#include "rt4/Bzip2DState.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Bzip2DState -----------------------------------------------------------

Bzip2DState::Bzip2DState() {
    this->mfta = jvm::JArray<jbyte>(4096);  // field initializer
    this->inUse = jvm::JArray<jboolean>(256);  // field initializer
    this->perm = jvm::newArray2D<jint>(6, 258);  // field initializer
    this->seqToUnseq = jvm::JArray<jbyte>(256);  // field initializer
    this->base = jvm::newArray2D<jint>(6, 258);  // field initializer
    this->limit = jvm::newArray2D<jint>(6, 258);  // field initializer
    this->unfztab = jvm::JArray<jint>(256);  // field initializer
    this->cftab = jvm::JArray<jint>(257);  // field initializer
    this->selector = jvm::JArray<jbyte>(18002);  // field initializer
    this->inUse16 = jvm::JArray<jboolean>(16);  // field initializer
    this->mtfbase = jvm::JArray<jint>(16);  // field initializer
    this->selectorMtf = jvm::JArray<jbyte>(18002);  // field initializer
    this->minLens = jvm::JArray<jint>(6);  // field initializer
    this->len = jvm::newArray2D<jbyte>(6, 258);  // field initializer
}

Bzip2DState::~Bzip2DState() {
}


} // namespace rt4
