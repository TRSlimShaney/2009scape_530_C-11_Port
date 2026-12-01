// rt4/TextureOpColorGradient.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpColorGradient.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpColorGradient ------------------------------------------------

// client!um.<init> ()V
TextureOpColorGradient::TextureOpColorGradient() : TextureOp(1, false) {
    this->colors = jvm::JArray<jint>(257);  // field initializer
}

TextureOpColorGradient::~TextureOpColorGradient() {
}

// client!um.e (I)V
void TextureOpColorGradient::postDecode() {
    if (this->samples == nullptr) {
        this->setPreset(1);
    }
    this->interpolate();
}

// client!um.a (IZ)V
void TextureOpColorGradient::setPreset(jint preset) {
    if (preset == 0) {
        return;
    }
    if (preset == 1) {
        this->samples = jvm::newArray2D<jint>(2, 4);
        this->samples[0][1] = 0;
        this->samples[0][0] = 0;
        this->samples[1][0] = 4096;
        this->samples[0][3] = 0;
        this->samples[1][1] = 4096;
        this->samples[0][2] = 0;
        this->samples[1][2] = 4096;
        this->samples[1][3] = 4096;
    } else if (preset == 2) {
        this->samples = jvm::newArray2D<jint>(8, 4);
        this->samples[0][0] = 0;
        this->samples[1][0] = 2867;
        this->samples[2][0] = 3072;
        this->samples[0][2] = 2602;
        this->samples[3][0] = 3276;
        this->samples[0][3] = 2361;
        this->samples[1][3] = 1558;
        this->samples[4][0] = 3481;
        this->samples[5][0] = 3686;
        this->samples[2][3] = 1413;
        this->samples[3][3] = 947;
        this->samples[4][3] = 722;
        this->samples[6][0] = 3891;
        this->samples[1][2] = 1799;
        this->samples[7][0] = 4096;
        this->samples[5][3] = 1766;
        this->samples[2][2] = 1734;
        this->samples[3][2] = 1220;
        this->samples[4][2] = 963;
        this->samples[5][2] = 2152;
        this->samples[6][3] = 915;
        this->samples[7][3] = 1140;
        this->samples[0][1] = 2650;
        this->samples[6][2] = 1060;
        this->samples[1][1] = 2313;
        this->samples[2][1] = 2618;
        this->samples[3][1] = 2296;
        this->samples[4][1] = 2072;
        this->samples[7][2] = 1413;
        this->samples[5][1] = 2730;
        this->samples[6][1] = 2232;
        this->samples[7][1] = 1686;
    } else if (preset == 3) {
        this->samples = jvm::newArray2D<jint>(7, 4);
        this->samples[0][0] = 0;
        this->samples[0][3] = 4096;
        this->samples[1][3] = 4096;
        this->samples[2][3] = 0;
        this->samples[1][0] = 663;
        this->samples[0][1] = 0;
        this->samples[3][3] = 0;
        this->samples[1][1] = 0;
        this->samples[2][0] = 1363;
        this->samples[2][1] = 0;
        this->samples[4][3] = 0;
        this->samples[5][3] = 4096;
        this->samples[6][3] = 4096;
        this->samples[3][0] = 2048;
        this->samples[4][0] = 2727;
        this->samples[5][0] = 3411;
        this->samples[6][0] = 4096;
        this->samples[3][1] = 4096;
        this->samples[4][1] = 4096;
        this->samples[5][1] = 4096;
        this->samples[6][1] = 0;
        this->samples[0][2] = 0;
        this->samples[1][2] = 4096;
        this->samples[2][2] = 4096;
        this->samples[3][2] = 4096;
        this->samples[4][2] = 0;
        this->samples[5][2] = 0;
        this->samples[6][2] = 0;
    } else if (preset == 4) {
        this->samples = jvm::newArray2D<jint>(6, 4);
        this->samples[0][3] = 0;
        this->samples[0][0] = 0;
        this->samples[0][2] = 0;
        this->samples[1][0] = 1843;
        this->samples[1][2] = 0;
        this->samples[2][2] = 0;
        this->samples[1][3] = 1493;
        this->samples[2][3] = 2939;
        this->samples[3][3] = 3565;
        this->samples[3][2] = 1124;
        this->samples[4][3] = 4031;
        this->samples[0][1] = 0;
        this->samples[1][1] = 0;
        this->samples[5][3] = 4096;
        this->samples[4][2] = 3084;
        this->samples[2][0] = 2457;
        this->samples[2][1] = 0;
        this->samples[3][0] = 2781;
        this->samples[4][0] = 3481;
        this->samples[3][1] = 0;
        this->samples[4][1] = 546;
        this->samples[5][2] = 4096;
        this->samples[5][0] = 4096;
        this->samples[5][1] = 4096;
    } else if (preset == 5) {
        this->samples = jvm::newArray2D<jint>(16, 4);
        this->samples[0][3] = 321;
        this->samples[0][0] = 0;
        this->samples[0][2] = 192;
        this->samples[1][0] = 155;
        this->samples[1][3] = 562;
        this->samples[1][2] = 449;
        this->samples[2][0] = 389;
        this->samples[3][0] = 671;
        this->samples[2][2] = 690;
        this->samples[0][1] = 80;
        this->samples[1][1] = 321;
        this->samples[4][0] = 897;
        this->samples[3][2] = 995;
        this->samples[4][2] = 1397;
        this->samples[2][1] = 578;
        this->samples[2][3] = 803;
        this->samples[5][0] = 1175;
        this->samples[6][0] = 1368;
        this->samples[5][2] = 1429;
        this->samples[3][1] = 947;
        this->samples[7][0] = 1507;
        this->samples[4][1] = 1285;
        this->samples[6][2] = 1461;
        this->samples[8][0] = 1736;
        this->samples[3][3] = 1140;
        this->samples[9][0] = 2088;
        this->samples[7][2] = 1525;
        this->samples[4][3] = 1509;
        this->samples[5][1] = 1525;
        this->samples[6][1] = 1734;
        this->samples[5][3] = 1413;
        this->samples[8][2] = 1590;
        this->samples[10][0] = 2355;
        this->samples[9][2] = 2056;
        this->samples[7][1] = 1413;
        this->samples[11][0] = 2691;
        this->samples[12][0] = 3031;
        this->samples[6][3] = 1333;
        this->samples[10][2] = 2586;
        this->samples[11][2] = 3148;
        this->samples[13][0] = 3522;
        this->samples[14][0] = 3727;
        this->samples[7][3] = 1702;
        this->samples[8][1] = 1108;
        this->samples[9][1] = 1766;
        this->samples[10][1] = 2409;
        this->samples[15][0] = 4096;
        this->samples[12][2] = 3710;
        this->samples[11][1] = 3116;
        this->samples[13][2] = 3421;
        this->samples[12][1] = 3806;
        this->samples[13][1] = 3437;
        this->samples[14][1] = 3116;
        this->samples[15][1] = 2377;
        this->samples[8][3] = 2056;
        this->samples[9][3] = 2666;
        this->samples[14][2] = 3148;
        this->samples[15][2] = 2505;
        this->samples[10][3] = 3276;
        this->samples[11][3] = 3228;
        this->samples[12][3] = 3196;
        this->samples[13][3] = 3019;
        this->samples[14][3] = 3228;
        this->samples[15][3] = 2746;
    } else if (preset == 6) {
        this->samples = jvm::newArray2D<jint>(4, 4);
        this->samples[0][3] = 0;
        this->samples[0][2] = 4096;
        this->samples[1][3] = 0;
        this->samples[0][1] = 0;
        this->samples[2][3] = 0;
        this->samples[3][3] = 0;
        this->samples[0][0] = 2048;
        this->samples[1][1] = 4096;
        this->samples[1][0] = 2867;
        this->samples[2][1] = 4096;
        this->samples[1][2] = 4096;
        this->samples[2][2] = 4096;
        this->samples[3][1] = 4096;
        this->samples[2][0] = 3276;
        this->samples[3][2] = 0;
        this->samples[3][0] = 4096;
    } else {
        throw jvm::RuntimeException(jvm::String("Invalid gradient preset"));
    }
}

// client!um.a (ILclient!wa;Z)V
void TextureOpColorGradient::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode != 0) {
        return;
    }
    jint presetId = buf->g1();
    if (presetId != 0) {
        this->setPreset(presetId);
        return;
    }
    this->samples = jvm::newArray2D<jint>(buf->g1(), 4);
    for (jint i = 0; i < this->samples.length(); i++) {
        this->samples[i][0] = buf->g2();
        this->samples[i][1] = buf->g1() << 4;
        this->samples[i][2] = buf->g1() << 4;
        this->samples[i][3] = buf->g1() << 4;
    }
}

// client!um.h (I)V
void TextureOpColorGradient::interpolate() {
    jint count = this->samples.length();
    if (count <= 0) {
        return;
    }
    for (jint i = 0; i < 257; i++) {
        jint sampleIdx = 0;
        jint value = i << 4;
        for (jint j = 0; count > j && value >= this->samples[j][0]; j++) {
            sampleIdx++;
        }
        jint r = 0;
        jint g = 0;
        jint b = 0;
        jvm::JArray<jint> sample;
        if (count > sampleIdx) {
            sample = this->samples[sampleIdx];
            if (sampleIdx > 0) {
                jvm::JArray<jint> prevSample = this->samples[sampleIdx - 1];
                jint t = jvm::idiv(((value - prevSample[0]) << 12), (sample[0] - prevSample[0]));
                jint invT = 4096 - t;
                b = (prevSample[3] * invT + sample[3] * t) >> 12;
                r = (invT * prevSample[1] + t * sample[1]) >> 12;
                g = (invT * prevSample[2] + t * sample[2]) >> 12;
            } else {
                r = sample[1];
                b = sample[3];
                g = sample[2];
            }
        } else {
            sample = this->samples[count - 1];
            b = sample[3];
            g = sample[2];
            r = sample[1];
        }
        r >>= 4;
        g >>= 4;
        if (r < 0) {
            r = 0;
        } else if (r > 255) {
            r = 255;
        }
        if (g < 0) {
            g = 0;
        } else if (g > 255) {
            g = 255;
        }
        b >>= 4;
        if (b < 0) {
            b = 0;
        } else if (b > 255) {
            b = 255;
        }
        this->colors[i] = b | (g << 8) | (r << 16);
    }
}

// client!um.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpColorGradient::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jint> input = this->getChildMonochromeOutput(0, row);
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> destB = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            jint idx = input[i] >> 4;
            if (idx < 0) {
                idx = 0;
            }
            if (idx > 256) {
                idx = 256;
            }
            idx = this->colors[idx];
            destR[i] = (idx >> 12) & 0xFF0;
            destG[i] = (idx >> 4) & 0xFF0;
            destB[i] = (idx & 0xFF) << 4;
        }
    }
    return output;
}


} // namespace rt4
