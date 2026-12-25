#include "rt4/Bzip2DState.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Bzip2DState::Bzip2DState() {
    mfta = JArray<int8_t>(4096);
    inUse = JArray<bool>(256);
    perm = newArray2D<int>(6, 258);
    seqToUnseq = JArray<int8_t>(256);
    base = newArray2D<int>(6, 258);
    limit = newArray2D<int>(6, 258);
    unfztab = JArray<int>(256);
    cftab = JArray<int>(257);
    selector = JArray<int8_t>(18002);
    inUse16 = JArray<bool>(16);
    mtfbase = JArray<int>(16);
    selectorMtf = JArray<int8_t>(18002);
    minLens = JArray<int>(6);
    len = newArray2D<int8_t>(6, 258);
}

Bzip2DState::~Bzip2DState() {
}

} // namespace rt4
