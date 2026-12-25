#include "rt4/Bzip2DState.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Bzip2DState::Bzip2DState() {
    mfta = jvm::JArray<int8_t>(4096);
    inUse = jvm::JArray<bool>(256);
    perm = jvm::newArray2D<int>(6, 258);
    seqToUnseq = jvm::JArray<int8_t>(256);
    base = jvm::newArray2D<int>(6, 258);
    limit = jvm::newArray2D<int>(6, 258);
    unfztab = jvm::JArray<int>(256);
    cftab = jvm::JArray<int>(257);
    selector = jvm::JArray<int8_t>(18002);
    inUse16 = jvm::JArray<bool>(16);
    mtfbase = jvm::JArray<int>(16);
    selectorMtf = jvm::JArray<int8_t>(18002);
    minLens = jvm::JArray<int>(6);
    len = jvm::newArray2D<int8_t>(6, 258);
}

Bzip2DState::~Bzip2DState() {
}

} // namespace rt4
