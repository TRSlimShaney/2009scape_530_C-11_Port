// rt4/Bzip2DState.java -> C++11. Hand-ported.
#ifndef RT4_BZIP2DSTATE_H
#define RT4_BZIP2DSTATE_H

#include "jvm/jvm.h"

namespace rt4 {

// client!bb
class Bzip2DState : public jvm::JObject {  // Java class
public:
    jbyte stateOutCh{};  // client!bb.e B
    jvm::JArray<jbyte> strmNextOut;  // client!bb.k [B
    jint saveNblock{};  // client!bb.o I
    jint strmAvailOut{};  // client!bb.u I
    jvm::JArray<jbyte> strmNextIn;  // client!bb.v [B
    jint bsLive{};  // client!bb.w I
    jint k0{};  // client!bb.x I
    jint nblockused{};  // client!bb.z I
    jint tPos{};  // client!bb.B I
    jint origPtr{};  // client!bb.D I
    jint nInUse{};  // client!bb.F I
    jint bsBuff{};  // client!bb.I I
    jint strmTotalOutLo32{};  // client!bb.J I
    jint blockSize100k{};  // client!bb.K I
    jint stateOutLen{};  // client!bb.L I
    jint strmTotalInLo32{};  // client!bb.P I
    jvm::JArray<jbyte> mfta;  // client!bb.b [B
    jvm::JArray<jboolean> inUse;  // client!bb.f [Z
    jvm::JArray<jvm::JArray<jint> > perm;  // client!bb.d [[I
    jvm::JArray<jbyte> seqToUnseq;  // client!bb.h [B
    jvm::JArray<jvm::JArray<jint> > base;  // client!bb.a [[I
    jint strmNextOutPtr = 0;  // client!bb.l I
    jvm::JArray<jvm::JArray<jint> > limit;  // client!bb.i [[I
    jint strmNextInPtr = 0;  // client!bb.j I
    jvm::JArray<jint> unfztab;  // client!bb.C [I
    jvm::JArray<jint> cftab;  // client!bb.p [I
    jvm::JArray<jbyte> selector;  // client!bb.y [B
    jvm::JArray<jboolean> inUse16;  // client!bb.r [Z
    jvm::JArray<jint> mtfbase;  // client!bb.q [I
    jvm::JArray<jbyte> selectorMtf;  // client!bb.H [B
    jvm::JArray<jint> minLens;  // client!bb.G [I
    jvm::JArray<jvm::JArray<jbyte> > len;  // client!bb.O [[B

    Bzip2DState();
    virtual ~Bzip2DState();

};

} // namespace rt4

#endif
