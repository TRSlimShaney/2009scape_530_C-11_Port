#ifndef RT4_BZIP2DSTATE_H
#define RT4_BZIP2DSTATE_H

#include "jvm/jvm.h"

namespace rt4 {

class Bzip2DState : public jvm::JObject {
public:
    int8_t stateOutCh{};
    JArray<int8_t> strmNextOut;
    int saveNblock{};
    int strmAvailOut{};
    JArray<int8_t> strmNextIn;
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
    JArray<int8_t> mfta;
    JArray<bool> inUse;
    JArray<JArray<int>> perm;
    JArray<int8_t> seqToUnseq;
    JArray<JArray<int>> base;
    int strmNextOutPtr = 0;
    JArray<JArray<int>> limit;
    int strmNextInPtr = 0;
    JArray<int> unfztab;
    JArray<int> cftab;
    JArray<int8_t> selector;
    JArray<bool> inUse16;
    JArray<int> mtfbase;
    JArray<int8_t> selectorMtf;
    JArray<int> minLens;
    JArray<JArray<int8_t>> len;

    Bzip2DState();
    virtual ~Bzip2DState();

};

} // namespace rt4

#endif
