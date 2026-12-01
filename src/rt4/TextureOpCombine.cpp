// rt4/TextureOpCombine.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpCombine.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpCombine ------------------------------------------------------

// client!pi.<init> ()V
TextureOpCombine::TextureOpCombine() : TextureOp(2, false) {
}

TextureOpCombine::~TextureOpCombine() {
}

// client!pi.a (IB)[I
jvm::JArray<jint> TextureOpCombine::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> inputA = this->getChildMonochromeOutput(0, row);
        jvm::JArray<jint> inputB = this->getChildMonochromeOutput(1, row);
        jint func = this->function;
        if (func == 1) {
            for (func = 0; func < Texture::width; func++) {
                output[func] = inputB[func] + inputA[func];
            }
        } else if (func == 2) {
            for (func = 0; func < Texture::width; func++) {
                output[func] = inputA[func] - inputB[func];
            }
        } else if (func == 3) {
            for (func = 0; func < Texture::width; func++) {
                output[func] = (inputB[func] * inputA[func]) >> 12;
            }
        } else {
            jint b = 0;
            if (func == 4) {
                for (func = 0; func < Texture::width; func++) {
                    b = inputB[func];
                    output[func] = b == 0 ? 4096 : jvm::idiv((inputA[func] << 12), b);
                }
            } else if (func == 5) {
                for (func = 0; func < Texture::width; func++) {
                    output[func] = 4096 - (((4096 - inputA[func]) * (-inputB[func] + 4096)) >> 12);
                }
            } else if (func == 6) {
                for (func = 0; func < Texture::width; func++) {
                    b = inputB[func];
                    output[func] = b >= 2048 ? 4096 - (((4096 - inputA[func]) * (-b + 4096)) >> 11) : (b * inputA[func]) >> 11;
                }
            } else {
                jint a = 0;
                if (func == 7) {
                    for (func = 0; func < Texture::width; func++) {
                        a = inputA[func];
                        output[func] = a == 4096 ? 4096 : jvm::idiv((inputB[func] << 12), (4096 - a));
                    }
                } else if (func == 8) {
                    for (func = 0; func < Texture::width; func++) {
                        a = inputA[func];
                        output[func] = a == 0 ? 0 : 4096 - jvm::idiv(((4096 - inputB[func]) << 12), a);
                    }
                } else if (func == 9) {
                    for (func = 0; func < Texture::width; func++) {
                        b = inputB[func];
                        a = inputA[func];
                        output[func] = a < b ? a : b;
                    }
                } else if (func == 10) {
                    for (func = 0; func < Texture::width; func++) {
                        b = inputB[func];
                        a = inputA[func];
                        output[func] = a > b ? a : b;
                    }
                } else if (func == 11) {
                    for (func = 0; func < Texture::width; func++) {
                        a = inputA[func];
                        b = inputB[func];
                        output[func] = b < a ? a - b : b - a;
                    }
                } else if (func == 12) {
                    for (func = 0; func < Texture::width; func++) {
                        a = inputA[func];
                        b = inputB[func];
                        output[func] = b + a - ((a * b) >> 11);
                    }
                }
            }
        }
    }
    return output;
}

// client!pi.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpCombine::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > inputA = this->getChildColorOutput(row, 0);
        jvm::JArray<jvm::JArray<jint> > inputB = this->getChildColorOutput(row, 1);
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        jvm::JArray<jint> srcAR = inputA[0];
        jvm::JArray<jint> srcAG = inputA[1];
        jvm::JArray<jint> srcAB = inputA[2];
        jvm::JArray<jint> srcBR = inputB[0];
        jvm::JArray<jint> srcBG = inputB[1];
        jvm::JArray<jint> srcBB = inputB[2];
        jint func = this->function;
        if (func == 1) {
            for (func = 0; func < Texture::width; func++) {
                destR[func] = srcBR[func] + srcAR[func];
                destG[func] = srcBG[func] + srcAG[func];
                destB[func] = srcAB[func] + srcBB[func];
            }
        } else if (func == 2) {
            for (func = 0; func < Texture::width; func++) {
                destR[func] = srcAR[func] - srcBR[func];
                destG[func] = srcAG[func] - srcBG[func];
                destB[func] = srcAB[func] - srcBB[func];
            }
        } else if (func == 3) {
            for (func = 0; func < Texture::width; func++) {
                destR[func] = (srcBR[func] * srcAR[func]) >> 12;
                destG[func] = (srcAG[func] * srcBG[func]) >> 12;
                destB[func] = (srcBB[func] * srcAB[func]) >> 12;
            }
        } else {
            jint bR = 0;
            jint bG = 0;
            jint bB = 0;
            if (func == 4) {
                for (func = 0; func < Texture::width; func++) {
                    bB = srcBB[func];
                    bG = srcBG[func];
                    bR = srcBR[func];
                    destR[func] = bR == 0 ? 4096 : jvm::idiv((srcAR[func] << 12), bR);
                    destG[func] = bG == 0 ? 4096 : jvm::idiv((srcAG[func] << 12), bG);
                    destB[func] = bB == 0 ? 4096 : jvm::idiv((srcAB[func] << 12), bB);
                }
            } else if (func == 5) {
                for (func = 0; func < Texture::width; func++) {
                    destR[func] = 4096 - (((4096 - srcBR[func]) * (4096 - srcAR[func])) >> 12);
                    destG[func] = 4096 - (((4096 - srcBG[func]) * (-srcAG[func] + 4096)) >> 12);
                    destB[func] = 4096 - (((4096 - srcBB[func]) * (-srcAB[func] + 4096)) >> 12);
                }
            } else if (func == 6) {
                for (func = 0; func < Texture::width; func++) {
                    bB = srcBB[func];
                    bR = srcBR[func];
                    bG = srcBG[func];
                    destR[func] = bR >= 2048 ? 4096 - (((4096 - bR) * (-srcAR[func] + 4096)) >> 11) : (bR * srcAR[func]) >> 11;
                    destG[func] = bG < 2048 ? (bG * srcAG[func]) >> 11 : 4096 - (((4096 - bG) * (-srcAG[func] + 4096)) >> 11);
                    destB[func] = bB >= 2048 ? 4096 - (((4096 - bB) * (-srcAB[func] + 4096)) >> 11) : (srcAB[func] * bB) >> 11;
                }
            } else {
                jint aR = 0;
                jint aG = 0;
                jint aB = 0;
                if (func == 7) {
                    for (func = 0; func < Texture::width; func++) {
                        aB = srcAB[func];
                        aR = srcAR[func];
                        aG = srcAG[func];
                        destR[func] = aR == 4096 ? 4096 : jvm::idiv((srcBR[func] << 12), (4096 - aR));
                        destG[func] = aG == 4096 ? 4096 : jvm::idiv((srcBG[func] << 12), (4096 - aG));
                        destB[func] = aB == 4096 ? 4096 : jvm::idiv((srcBB[func] << 12), (4096 - aB));
                    }
                } else if (func == 8) {
                    for (func = 0; func < Texture::width; func++) {
                        aR = srcAR[func];
                        aG = srcAG[func];
                        aB = srcAB[func];
                        destR[func] = aR == 0 ? 0 : 4096 - jvm::idiv(((4096 - srcBR[func]) << 12), aR);
                        destG[func] = aG == 0 ? 0 : 4096 - jvm::idiv(((4096 - srcBG[func]) << 12), aG);
                        destB[func] = aB == 0 ? 0 : 4096 - jvm::idiv(((4096 - srcBB[func]) << 12), aB);
                    }
                } else if (func == 9) {
                    for (func = 0; func < Texture::width; func++) {
                        aB = srcAB[func];
                        bB = srcBB[func];
                        bG = srcBG[func];
                        aG = srcAG[func];
                        bR = srcBR[func];
                        aR = srcAR[func];
                        destR[func] = aR >= bR ? bR : aR;
                        destG[func] = aG >= bG ? bG : aG;
                        destB[func] = aB < bB ? aB : bB;
                    }
                } else if (func == 10) {
                    for (func = 0; func < Texture::width; func++) {
                        bB = srcBB[func];
                        aB = srcAB[func];
                        bG = srcBG[func];
                        aR = srcAR[func];
                        aG = srcAG[func];
                        bR = srcBR[func];
                        destR[func] = bR < aR ? aR : bR;
                        destG[func] = aG > bG ? aG : bG;
                        destB[func] = bB < aB ? aB : bB;
                    }
                } else if (func == 11) {
                    for (func = 0; func < Texture::width; func++) {
                        bG = srcBG[func];
                        bR = srcBR[func];
                        aG = srcAG[func];
                        aR = srcAR[func];
                        aB = srcAB[func];
                        bB = srcBB[func];
                        destR[func] = aR > bR ? aR - bR : -aR + bR;
                        destG[func] = aG > bG ? aG - bG : -aG + bG;
                        destB[func] = bB < aB ? aB - bB : -aB + bB;
                    }
                } else if (func == 12) {
                    for (func = 0; func < Texture::width; func++) {
                        aR = srcAR[func];
                        bB = srcBB[func];
                        bR = srcBR[func];
                        bG = srcBG[func];
                        aB = srcAB[func];
                        aG = srcAG[func];
                        destR[func] = bR + aR - ((bR * aR) >> 11);
                        destG[func] = bG + aG - ((aG * bG) >> 11);
                        destB[func] = bB + aB - ((aB * bB) >> 11);
                    }
                }
            }
        }
    }
    return output;
}

// client!pi.a (ILclient!wa;Z)V
void TextureOpCombine::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->function = buf->g1();
    } else if (opcode == 1) {
        this->monochrome = buf->g1() == 1;
    }
}


} // namespace rt4
