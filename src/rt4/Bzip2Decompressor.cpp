#include "rt4/Bzip2Decompressor.h"

#include "rt4/Bzip2DState.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<Bzip2DState> Bzip2Decompressor::state;
jvm::JArray<int> Bzip2Decompressor::tt;
jvm::Monitor Bzip2Decompressor::stateMonitor;

Bzip2Decompressor::Bzip2Decompressor() {
}

Bzip2Decompressor::~Bzip2Decompressor() {
}

int Bzip2Decompressor::getBits(int nBits, jvm::Ref<Bzip2DState> state) {
    while (state->bsLive < nBits) {
        state->bsBuff = jvm::ishl(state->bsBuff, 8) | (state->strmNextIn[state->strmNextInPtr] & 0xFF);
        state->bsLive += 8;
        state->strmNextInPtr++;
        state->strmTotalInLo32++;
    }
    int result = (state->bsBuff >> (state->bsLive - nBits)) & ((1 << nBits) - 1);
    state->bsLive -= nBits;
    return result;
}

void Bzip2Decompressor::unRleObufToOutputFast(jvm::Ref<Bzip2DState> state) {
    int8_t ch = state->stateOutCh;
    int len = state->stateOutLen;
    int nblockused = state->nblockused;
    int k0 = state->k0;
    JArray<int> ttArr = tt;
    int tPos = state->tPos;
    JArray<int8_t> outBuf = state->strmNextOut;
    int outPtr = state->strmNextOutPtr;
    int availOut = state->strmAvailOut;
    int origAvailOut = availOut;
    int nblockMax = state->saveNblock + 1;
    while (true) {  // returnNotr:
        if (len > 0) {
            while (true) {
                if (availOut == 0) {
                    goto returnNotr;
                }
                if (len == 1) {
                    if (availOut == 0) {
                        len = 1;
                        goto returnNotr;
                    }
                    outBuf[outPtr] = ch;
                    outPtr++;
                    availOut--;
                    break;
                }
                outBuf[outPtr] = ch;
                len--;
                outPtr++;
                availOut--;
            }
        }
        {
            bool continueLoop = true;
            int8_t nextByte;
            while (continueLoop) {
                continueLoop = false;
                if (nblockused == nblockMax) {
                    len = 0;
                    goto returnNotr;
                }
                ch = jvm::i2b(k0);
                tPos = ttArr[tPos];
                nextByte = jvm::i2b(tPos & 0xFF);
                tPos >>= 8;
                nblockused++;
                if (nextByte != k0) {
                    k0 = nextByte;
                    if (availOut == 0) {
                        len = 1;
                        goto returnNotr;
                    }
                    outBuf[outPtr] = ch;
                    outPtr++;
                    availOut--;
                    continueLoop = true;
                } else if (nblockused == nblockMax) {
                    if (availOut == 0) {
                        len = 1;
                        goto returnNotr;
                    }
                    outBuf[outPtr] = ch;
                    outPtr++;
                    availOut--;
                    continueLoop = true;
                }
            }
            len = 2;
            tPos = ttArr[tPos];
            nextByte = jvm::i2b(tPos & 0xFF);
            tPos >>= 8;
            nblockused++;
            if (nblockused != nblockMax) {
                if (nextByte == k0) {
                    len = 3;
                    tPos = ttArr[tPos];
                    nextByte = jvm::i2b(tPos & 0xFF);
                    tPos >>= 8;
                    nblockused++;
                    if (nblockused != nblockMax) {
                        if (nextByte == k0) {
                            tPos = ttArr[tPos];
                            nextByte = jvm::i2b(tPos & 0xFF);
                            tPos >>= 8;
                            nblockused++;
                            len = (nextByte & 0xFF) + 4;
                            tPos = ttArr[tPos];
                            k0 = jvm::i2b(tPos & 0xFF);
                            tPos >>= 8;
                            nblockused++;
                        } else {
                            k0 = nextByte;
                        }
                    }
                } else {
                    k0 = nextByte;
                }
            }
        }
    }
returnNotr:
    state->strmTotalOutLo32 += origAvailOut - availOut;
    state->stateOutCh = ch;
    state->stateOutLen = len;
    state->nblockused = nblockused;
    state->k0 = k0;
    tt = ttArr;
    state->tPos = tPos;
    state->strmNextOut = outBuf;
    state->strmNextOutPtr = outPtr;
    state->strmAvailOut = availOut;
}

void Bzip2Decompressor::hbCreateDecodeTables(jvm::JArray<int> limit, jvm::JArray<int> base, jvm::JArray<int> perm, jvm::JArray<int8_t> len, int minLen, int maxLen, int alphaSize) {
    int pp = 0;
    int i;
    for (i = minLen; i <= maxLen; i++) {
        for (int j = 0; j < alphaSize; j++) {
            if (len[j] == i) {
                perm[pp] = j;
                pp++;
            }
        }
    }
    for (i = 0; i < 23; i++) {
        base[i] = 0;
    }
    for (i = 0; i < alphaSize; i++) {
        base[len[i] + 1]++;
    }
    for (i = 1; i < 23; i++) {
        base[i] += base[i - 1];
    }
    for (i = 0; i < 23; i++) {
        limit[i] = 0;
    }
    int vec = 0;
    for (i = minLen; i <= maxLen; i++) {
        vec += base[i + 1] - base[i];
        limit[i] = vec - 1;
        vec = jvm::ishl(vec, 1);
    }
    for (i = minLen + 1; i <= maxLen; i++) {
        base[i] = jvm::ishl(limit[i - 1] + 1, 1) - base[i];
    }
}

void Bzip2Decompressor::makeMapsD(jvm::Ref<Bzip2DState> state) {
    state->nInUse = 0;
    for (int i = 0; i < 256; i++) {
        if (state->inUse[i]) {
            state->seqToUnseq[state->nInUse] = jvm::i2b(i);
            state->nInUse++;
        }
    }
}

int8_t Bzip2Decompressor::getUchar(jvm::Ref<Bzip2DState> state) {
    return jvm::i2b(getBits(8, state));
}

void Bzip2Decompressor::decompress(jvm::Ref<Bzip2DState> state) {
    state->blockSize100k = 1;
    if (tt == nullptr) {
        tt = JArray<int>(state->blockSize100k * 100000);
    }
    bool newBlock = true;
    while (true) {
        while (newBlock) {
            int8_t uc = getUchar(state);
            if (uc == 23) {
                return;
            }
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getUchar(state);
            uc = getBit(state);
            state->origPtr = 0;
            uc = getUchar(state);
            state->origPtr = jvm::ishl(state->origPtr, 8) | (uc & 0xFF);
            uc = getUchar(state);
            state->origPtr = jvm::ishl(state->origPtr, 8) | (uc & 0xFF);
            uc = getUchar(state);
            state->origPtr = jvm::ishl(state->origPtr, 8) | (uc & 0xFF);
            int i;
            for (i = 0; i < 16; i++) {
                uc = getBit(state);
                state->inUse16[i] = uc == 1;
            }
            for (i = 0; i < 256; i++) {
                state->inUse[i] = false;
            }
            int j;
            for (i = 0; i < 16; i++) {
                if (state->inUse16[i]) {
                    for (j = 0; j < 16; j++) {
                        uc = getBit(state);
                        if (uc == 1) {
                            state->inUse[i * 16 + j] = true;
                        }
                    }
                }
            }
            makeMapsD(state);
            int alphaSize = state->nInUse + 2;
            int nGroups = getBits(3, state);
            int nSelectors = getBits(15, state);
            for (i = 0; i < nSelectors; i++) {
                j = 0;
                while (true) {
                    uc = getBit(state);
                    if (uc == 0) {
                        state->selectorMtf[i] = jvm::i2b(j);
                        break;
                    }
                    j++;
                }
            }
            JArray<int8_t> pos(6);
            int8_t v = 0;
            while (v < nGroups) {
                pos[v] = v;  // Java: pos[v] = v++;
                v++;
            }
            for (i = 0; i < nSelectors; i++) {
                v = state->selectorMtf[i];
                int8_t tmp = pos[v];
                while (v > 0) {
                    pos[v] = pos[v - 1];
                    v--;
                }
                pos[0] = tmp;
                state->selector[i] = tmp;
            }
            int t;
            for (t = 0; t < nGroups; t++) {
                int curr = getBits(5, state);
                for (i = 0; i < alphaSize; i++) {
                    while (true) {
                        uc = getBit(state);
                        if (uc == 0) {
                            state->len[t][i] = jvm::i2b(curr);
                            break;
                        }
                        uc = getBit(state);
                        if (uc == 0) {
                            curr++;
                        } else {
                            curr--;
                        }
                    }
                }
            }
            for (t = 0; t < nGroups; t++) {
                int8_t minLen = 32;
                int8_t maxLen = 0;
                for (i = 0; i < alphaSize; i++) {
                    if (state->len[t][i] > maxLen) {
                        maxLen = state->len[t][i];
                    }
                    if (state->len[t][i] < minLen) {
                        minLen = state->len[t][i];
                    }
                }
                hbCreateDecodeTables(state->limit[t], state->base[t], state->perm[t], state->len[t], minLen, maxLen, alphaSize);
                state->minLens[t] = minLen;
            }
            int eob = state->nInUse + 1;
            int8_t initGroupNo = -1;
            for (i = 0; i <= 255; i++) {
                state->unfztab[i] = 0;
            }
            int kk = 4095;
            int ii;
            int jj;
            for (ii = 15; ii >= 0; ii--) {
                for (jj = 15; jj >= 0; jj--) {
                    state->mfta[kk] = jvm::i2b(ii * 16 + jj);
                    kk--;
                }
                state->mtfbase[ii] = kk + 1;
            }
            int nblock = 0;
            int groupNo = initGroupNo + 1;
            int8_t groupSize = 50;
            int8_t gSel = state->selector[0];
            int gMinlen = state->minLens[gSel];
            JArray<int> gLimit = state->limit[gSel];
            JArray<int> gPerm = state->perm[gSel];
            JArray<int> gBase = state->base[gSel];
            int groupPos = groupSize - 1;
            int zn = gMinlen;
            int zvec;
            int8_t zj = 0;
            for (zvec = getBits(gMinlen, state); zvec > gLimit[zn]; zvec = jvm::ishl(zvec, 1) | zj) {
                zn++;
                zj = getBit(state);
            }
            int nextSym = gPerm[zvec - gBase[zn]];
            while (true) {
                while (nextSym != eob) {
                    if (nextSym == 0 || nextSym == 1) {
                        int es = -1;
                        int N = 1;
                        do {
                            if (nextSym == 0) {
                                es += N;
                            } else if (nextSym == 1) {
                                es += N * 2;
                            }
                            N *= 2;
                            if (groupPos == 0) {
                                groupNo++;
                                groupPos = 50;
                                gSel = state->selector[groupNo];
                                gMinlen = state->minLens[gSel];
                                gLimit = state->limit[gSel];
                                gPerm = state->perm[gSel];
                                gBase = state->base[gSel];
                            }
                            groupPos--;
                            zn = gMinlen;
                            for (zvec = getBits(gMinlen, state); zvec > gLimit[zn]; zvec = jvm::ishl(zvec, 1) | zj) {
                                zn++;
                                zj = getBit(state);
                            }
                            nextSym = gPerm[zvec - gBase[zn]];
                        } while (nextSym == 0 || nextSym == 1);
                        es++;
                        uc = state->seqToUnseq[state->mfta[state->mtfbase[0]] & 0xFF];
                        state->unfztab[uc & 0xFF] += es;
                        while (es > 0) {
                            tt[nblock] = uc & 0xFF;
                            nblock++;
                            es--;
                        }
                    } else {
                        int nn = nextSym - 1;
                        int pp;
                        if (nn < 16) {
                            pp = state->mtfbase[0];
                            uc = state->mfta[pp + nn];
                            while (nn > 3) {
                                int z = pp + nn;
                                state->mfta[z] = state->mfta[z - 1];
                                state->mfta[z - 1] = state->mfta[z - 2];
                                state->mfta[z - 2] = state->mfta[z - 3];
                                state->mfta[z - 3] = state->mfta[z - 4];
                                nn -= 4;
                            }
                            while (nn > 0) {
                                state->mfta[pp + nn] = state->mfta[pp + nn - 1];
                                nn--;
                            }
                            state->mfta[pp] = uc;
                        } else {
                            int lno = nn / 16;
                            int off = nn % 16;
                            pp = state->mtfbase[lno] + off;
                            uc = state->mfta[pp];
                            while (pp > state->mtfbase[lno]) {
                                state->mfta[pp] = state->mfta[pp - 1];
                                pp--;
                            }
                            state->mtfbase[lno]++;
                            while (lno > 0) {
                                state->mtfbase[lno]--;
                                state->mfta[state->mtfbase[lno]] = state->mfta[state->mtfbase[lno - 1] + 16 - 1];
                                lno--;
                            }
                            state->mtfbase[0]--;
                            state->mfta[state->mtfbase[0]] = uc;
                            if (state->mtfbase[0] == 0) {
                                kk = 4095;
                                for (ii = 15; ii >= 0; ii--) {
                                    for (jj = 15; jj >= 0; jj--) {
                                        state->mfta[kk] = state->mfta[state->mtfbase[ii] + jj];
                                        kk--;
                                    }
                                    state->mtfbase[ii] = kk + 1;
                                }
                            }
                        }
                        state->unfztab[state->seqToUnseq[uc & 0xFF] & 0xFF]++;
                        tt[nblock] = state->seqToUnseq[uc & 0xFF] & 0xFF;
                        nblock++;
                        if (groupPos == 0) {
                            groupNo++;
                            groupPos = 50;
                            gSel = state->selector[groupNo];
                            gMinlen = state->minLens[gSel];
                            gLimit = state->limit[gSel];
                            gPerm = state->perm[gSel];
                            gBase = state->base[gSel];
                        }
                        groupPos--;
                        zn = gMinlen;
                        for (zvec = getBits(gMinlen, state); zvec > gLimit[zn]; zvec = jvm::ishl(zvec, 1) | zj) {
                            zn++;
                            zj = getBit(state);
                        }
                        nextSym = gPerm[zvec - gBase[zn]];
                    }
                }
                state->stateOutLen = 0;
                state->stateOutCh = 0;
                state->cftab[0] = 0;
                for (i = 1; i <= 256; i++) {
                    state->cftab[i] = state->unfztab[i - 1];
                }
                for (i = 1; i <= 256; i++) {
                    state->cftab[i] += state->cftab[i - 1];
                }
                for (i = 0; i < nblock; i++) {
                    uc = jvm::i2b(tt[i] & 0xFF);
                    tt[state->cftab[uc & 0xFF]] |= i << 8;
                    state->cftab[uc & 0xFF]++;
                }
                state->tPos = tt[state->origPtr] >> 8;
                state->nblockused = 0;
                state->tPos = tt[state->tPos];
                state->k0 = jvm::i2b(state->tPos & 0xFF);
                state->tPos >>= 8;
                state->nblockused++;
                state->saveNblock = nblock;
                unRleObufToOutputFast(state);
                if (state->nblockused == state->saveNblock + 1 && state->stateOutLen == 0) {
                    newBlock = true;
                    break;
                }
                newBlock = false;
                break;
            }
        }
        return;
    }
}

int8_t Bzip2Decompressor::getBit(jvm::Ref<Bzip2DState> state) {
    return jvm::i2b(getBits(1, state));
}

int Bzip2Decompressor::bunzip2(jvm::JArray<int8_t> outBuf, int outLen, jvm::JArray<int8_t> inBuf, int inLen) {
    JSYNCHRONIZED(stateMonitor);
    state->strmNextIn = inBuf;
    state->strmNextInPtr = 9;
    state->strmNextOut = outBuf;
    state->strmNextOutPtr = 0;
    state->strmAvailOut = outLen;
    state->bsLive = 0;
    state->bsBuff = 0;
    state->strmTotalInLo32 = 0;
    state->strmTotalOutLo32 = 0;
    decompress(state);
    int bytesWritten = outLen - state->strmAvailOut;
    state->strmNextIn = nullptr;
    state->strmNextOut = nullptr;
    return bytesWritten;
}

// static initializers, in Java's textual order
void Bzip2Decompressor::clinit() {
    state = jvm::jnew<Bzip2DState>();
}

} // namespace rt4
