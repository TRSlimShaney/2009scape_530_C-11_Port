#ifndef RT4_BZIP2DSTATE_H
#define RT4_BZIP2DSTATE_H

#include "jvm/jvm.h"

namespace rt4 {

class Bzip2DState : public jvm::JObject {
public:
    int8_t stateOutCh{};
    jvm::JArray<int8_t> strmNextOut;
    int saveNblock{};
    int strmAvailOut{};
    jvm::JArray<int8_t> strmNextIn;
    int bsLive{};
    int k0{};
    int nblockused{};
    int tPos{};
    int origPtr{};
    int nInUse{};
    int bsBuff{};
    int strmTotalOutLo32{};
    int blockSize100k{};
    int stateOutLen{};
    int strmTotalInLo32{};
    jvm::JArray<int8_t> mfta;
    jvm::JArray<bool> inUse;
    jvm::JArray<jvm::JArray<int> > perm;
    jvm::JArray<int8_t> seqToUnseq;
    jvm::JArray<jvm::JArray<int> > base;
    int strmNextOutPtr = 0;
    jvm::JArray<jvm::JArray<int> > limit;
    int strmNextInPtr = 0;
    jvm::JArray<int> unfztab;
    jvm::JArray<int> cftab;
    jvm::JArray<int8_t> selector;
    jvm::JArray<bool> inUse16;
    jvm::JArray<int> mtfbase;
    jvm::JArray<int8_t> selectorMtf;
    jvm::JArray<int> minLens;
    jvm::JArray<jvm::JArray<int8_t> > len;

    Bzip2DState();
    virtual ~Bzip2DState();

};

} // namespace rt4

#endif
