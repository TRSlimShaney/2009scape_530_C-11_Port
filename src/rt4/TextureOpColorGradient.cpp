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

TextureOpColorGradient::TextureOpColorGradient() : TextureOp(1, false) {
    colors = jvm::JArray<int>(257);
}

TextureOpColorGradient::~TextureOpColorGradient() {
}

void TextureOpColorGradient::postDecode() {
    if (samples == nullptr) {
        setPreset(1);
    }
    interpolate();
}

void TextureOpColorGradient::setPreset(int preset) {
    if (preset == 0) {
        return;
    }
    if (preset == 1) {
        samples = jvm::newArray2D<int>(2, 4);
        samples[0][1] = 0;
        samples[0][0] = 0;
        samples[1][0] = 4096;
        samples[0][3] = 0;
        samples[1][1] = 4096;
        samples[0][2] = 0;
        samples[1][2] = 4096;
        samples[1][3] = 4096;
    } else if (preset == 2) {
        samples = jvm::newArray2D<int>(8, 4);
        samples[0][0] = 0;
        samples[1][0] = 2867;
        samples[2][0] = 3072;
        samples[0][2] = 2602;
        samples[3][0] = 3276;
        samples[0][3] = 2361;
        samples[1][3] = 1558;
        samples[4][0] = 3481;
        samples[5][0] = 3686;
        samples[2][3] = 1413;
        samples[3][3] = 947;
        samples[4][3] = 722;
        samples[6][0] = 3891;
        samples[1][2] = 1799;
        samples[7][0] = 4096;
        samples[5][3] = 1766;
        samples[2][2] = 1734;
        samples[3][2] = 1220;
        samples[4][2] = 963;
        samples[5][2] = 2152;
        samples[6][3] = 915;
        samples[7][3] = 1140;
        samples[0][1] = 2650;
        samples[6][2] = 1060;
        samples[1][1] = 2313;
        samples[2][1] = 2618;
        samples[3][1] = 2296;
        samples[4][1] = 2072;
        samples[7][2] = 1413;
        samples[5][1] = 2730;
        samples[6][1] = 2232;
        samples[7][1] = 1686;
    } else if (preset == 3) {
        samples = jvm::newArray2D<int>(7, 4);
        samples[0][0] = 0;
        samples[0][3] = 4096;
        samples[1][3] = 4096;
        samples[2][3] = 0;
        samples[1][0] = 663;
        samples[0][1] = 0;
        samples[3][3] = 0;
        samples[1][1] = 0;
        samples[2][0] = 1363;
        samples[2][1] = 0;
        samples[4][3] = 0;
        samples[5][3] = 4096;
        samples[6][3] = 4096;
        samples[3][0] = 2048;
        samples[4][0] = 2727;
        samples[5][0] = 3411;
        samples[6][0] = 4096;
        samples[3][1] = 4096;
        samples[4][1] = 4096;
        samples[5][1] = 4096;
        samples[6][1] = 0;
        samples[0][2] = 0;
        samples[1][2] = 4096;
        samples[2][2] = 4096;
        samples[3][2] = 4096;
        samples[4][2] = 0;
        samples[5][2] = 0;
        samples[6][2] = 0;
    } else if (preset == 4) {
        samples = jvm::newArray2D<int>(6, 4);
        samples[0][3] = 0;
        samples[0][0] = 0;
        samples[0][2] = 0;
        samples[1][0] = 1843;
        samples[1][2] = 0;
        samples[2][2] = 0;
        samples[1][3] = 1493;
        samples[2][3] = 2939;
        samples[3][3] = 3565;
        samples[3][2] = 1124;
        samples[4][3] = 4031;
        samples[0][1] = 0;
        samples[1][1] = 0;
        samples[5][3] = 4096;
        samples[4][2] = 3084;
        samples[2][0] = 2457;
        samples[2][1] = 0;
        samples[3][0] = 2781;
        samples[4][0] = 3481;
        samples[3][1] = 0;
        samples[4][1] = 546;
        samples[5][2] = 4096;
        samples[5][0] = 4096;
        samples[5][1] = 4096;
    } else if (preset == 5) {
        samples = jvm::newArray2D<int>(16, 4);
        samples[0][3] = 321;
        samples[0][0] = 0;
        samples[0][2] = 192;
        samples[1][0] = 155;
        samples[1][3] = 562;
        samples[1][2] = 449;
        samples[2][0] = 389;
        samples[3][0] = 671;
        samples[2][2] = 690;
        samples[0][1] = 80;
        samples[1][1] = 321;
        samples[4][0] = 897;
        samples[3][2] = 995;
        samples[4][2] = 1397;
        samples[2][1] = 578;
        samples[2][3] = 803;
        samples[5][0] = 1175;
        samples[6][0] = 1368;
        samples[5][2] = 1429;
        samples[3][1] = 947;
        samples[7][0] = 1507;
        samples[4][1] = 1285;
        samples[6][2] = 1461;
        samples[8][0] = 1736;
        samples[3][3] = 1140;
        samples[9][0] = 2088;
        samples[7][2] = 1525;
        samples[4][3] = 1509;
        samples[5][1] = 1525;
        samples[6][1] = 1734;
        samples[5][3] = 1413;
        samples[8][2] = 1590;
        samples[10][0] = 2355;
        samples[9][2] = 2056;
        samples[7][1] = 1413;
        samples[11][0] = 2691;
        samples[12][0] = 3031;
        samples[6][3] = 1333;
        samples[10][2] = 2586;
        samples[11][2] = 3148;
        samples[13][0] = 3522;
        samples[14][0] = 3727;
        samples[7][3] = 1702;
        samples[8][1] = 1108;
        samples[9][1] = 1766;
        samples[10][1] = 2409;
        samples[15][0] = 4096;
        samples[12][2] = 3710;
        samples[11][1] = 3116;
        samples[13][2] = 3421;
        samples[12][1] = 3806;
        samples[13][1] = 3437;
        samples[14][1] = 3116;
        samples[15][1] = 2377;
        samples[8][3] = 2056;
        samples[9][3] = 2666;
        samples[14][2] = 3148;
        samples[15][2] = 2505;
        samples[10][3] = 3276;
        samples[11][3] = 3228;
        samples[12][3] = 3196;
        samples[13][3] = 3019;
        samples[14][3] = 3228;
        samples[15][3] = 2746;
    } else if (preset == 6) {
        samples = jvm::newArray2D<int>(4, 4);
        samples[0][3] = 0;
        samples[0][2] = 4096;
        samples[1][3] = 0;
        samples[0][1] = 0;
        samples[2][3] = 0;
        samples[3][3] = 0;
        samples[0][0] = 2048;
        samples[1][1] = 4096;
        samples[1][0] = 2867;
        samples[2][1] = 4096;
        samples[1][2] = 4096;
        samples[2][2] = 4096;
        samples[3][1] = 4096;
        samples[2][0] = 3276;
        samples[3][2] = 0;
        samples[3][0] = 4096;
    } else {
        throw jvm::RuntimeException(jvm::String("Invalid gradient preset"));
    }
}

void TextureOpColorGradient::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode != 0) {
        return;
    }
    int presetId = buf->g1();
    if (presetId != 0) {
        setPreset(presetId);
        return;
    }
    samples = jvm::newArray2D<int>(buf->g1(), 4);
    for (int i = 0; i < samples.length(); i++) {
        samples[i][0] = buf->g2();
        samples[i][1] = buf->g1() << 4;
        samples[i][2] = buf->g1() << 4;
        samples[i][3] = buf->g1() << 4;
    }
}

void TextureOpColorGradient::interpolate() {
    int count = samples.length();
    if (count <= 0) {
        return;
    }
    for (int i = 0; i < 257; i++) {
        int sampleIdx = 0;
        int value = i << 4;
        for (int j = 0; count > j && value >= samples[j][0]; j++) {
            sampleIdx++;
        }
        int r = 0;
        int g = 0;
        int b = 0;
        jvm::JArray<int> sample;
        if (count > sampleIdx) {
            sample = samples[sampleIdx];
            if (sampleIdx > 0) {
                jvm::JArray<int> prevSample = samples[sampleIdx - 1];
                int t = jvm::idiv(((value - prevSample[0]) << 12), (sample[0] - prevSample[0]));
                int invT = 4096 - t;
                b = (prevSample[3] * invT + sample[3] * t) >> 12;
                r = (invT * prevSample[1] + t * sample[1]) >> 12;
                g = (invT * prevSample[2] + t * sample[2]) >> 12;
            } else {
                r = sample[1];
                b = sample[3];
                g = sample[2];
            }
        } else {
            sample = samples[count - 1];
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
        colors[i] = b | (g << 8) | (r << 16);
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpColorGradient::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<int> input = getChildMonochromeOutput(0, row);
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> destR = output[0];
        jvm::JArray<int> destB = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int idx = input[i] >> 4;
            if (idx < 0) {
                idx = 0;
            }
            if (idx > 256) {
                idx = 256;
            }
            idx = colors[idx];
            destR[i] = (idx >> 12) & 0xFF0;
            destG[i] = (idx >> 4) & 0xFF0;
            destB[i] = (idx & 0xFF) << 4;
        }
    }
    return output;
}

} // namespace rt4
