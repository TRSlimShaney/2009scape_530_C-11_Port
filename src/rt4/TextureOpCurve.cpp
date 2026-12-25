#include "rt4/TextureOpCurve.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpCurve::TextureOpCurve() : TextureOp(1, true) {
    lookupTable = jvm::JArray<int16_t>(257);
}

TextureOpCurve::~TextureOpCurve() {
}

void TextureOpCurve::buildLookupTable() {
    int mode = interpolationMode;
    int markerIdx = 0;
    int value = 0;
    jvm::JArray<int> prev;
    jvm::JArray<int> cur;
    int t = 0;
    int weight = 0;
    int result = 0;
    int nextVal = 0;
    if (mode == 2) {
        for (mode = 0; mode < 257; mode++) {
            value = mode << 4;
            for (markerIdx = 1; markers.length() - 1 > markerIdx && markers[markerIdx][0] <= value; markerIdx++) {
            }
            cur = markers[markerIdx];
            prev = markers[markerIdx - 1];
            t = getMarker(markerIdx - 2)[1];
            result = cur[1];
            weight = prev[1];
            int diff = result - t;
            nextVal = getMarker(markerIdx + 1)[1];
            int frac = jvm::idiv(((value - prev[0]) << 12), (cur[0] - prev[0]));
            int a = nextVal + weight - result - t;
            int fracSq = (frac * frac) >> 12;
            int b = t - weight - a;
            int c = (diff * frac) >> 12;
            int bTerm = (fracSq * b) >> 12;
            int aTerm = (fracSq * ((frac * a) >> 12)) >> 12;
            int interp = weight + bTerm + aTerm + c;
            if (interp <= -32768) {
                interp = -32767;
            }
            if (interp >= 32768) {
                interp = 32767;
            }
            lookupTable[mode] = (int16_t)interp;
        }
    } else if (mode == 1) {
        for (mode = 0; mode < 257; mode++) {
            value = mode << 4;
            for (markerIdx = 1; markerIdx < markers.length() - 1 && markers[markerIdx][0] <= value; markerIdx++) {
            }
            prev = markers[markerIdx - 1];
            cur = markers[markerIdx];
            t = jvm::idiv(((value - prev[0]) << 12), (cur[0] - prev[0]));
            weight = (4096 - TextureOp::COSINE[(t >> 5) & 0xFF]) >> 1;
            result = 4096 - weight;
            nextVal = (weight * cur[1] + prev[1] * result) >> 12;
            if (nextVal <= -32768) {
                nextVal = -32767;
            }
            if (nextVal >= 32768) {
                nextVal = 32767;
            }
            lookupTable[mode] = (int16_t)nextVal;
        }
    } else {
        for (mode = 0; mode < 257; mode++) {
            value = mode << 4;
            for (markerIdx = 1; markers.length() - 1 > markerIdx && markers[markerIdx][0] <= value; markerIdx++) {
            }
            cur = markers[markerIdx];
            prev = markers[markerIdx - 1];
            t = jvm::idiv(((value - prev[0]) << 12), (cur[0] - prev[0]));
            weight = 4096 - t;
            result = (cur[1] * t + weight * prev[1]) >> 12;
            if (result <= -32768) {
                result = -32767;
            }
            if (result >= 32768) {
                result = 32767;
            }
            lookupTable[mode] = (int16_t)result;
        }
    }
}

jvm::JArray<int> TextureOpCurve::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> input = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            int idx = input[i] >> 4;
            if (idx < 0) {
                idx = 0;
            }
            if (idx > 256) {
                idx = 256;
            }
            output[i] = (int)lookupTable[idx];
        }
    }
    return output;
}

void TextureOpCurve::postDecode() {
    if (markers == nullptr) {
        markers = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>{0, 0}, jvm::JArray<int>{4096, 4096}};
    }
    if (markers.length() < 2) {
        throw jvm::RuntimeException(jvm::String("Curve operation requires at least two markers"));
    }
    if (interpolationMode == 2) {
        initExtrapolationMarkers();
    }
    TextureOp::createTrigonometryTables();
    buildLookupTable();
}

void TextureOpCurve::initExtrapolationMarkers() {
    jvm::JArray<int> first = markers[0];
    jvm::JArray<int> second = markers[1];
    jvm::JArray<int> secondLast = markers[markers.length() - 2];
    jvm::JArray<int> last = markers[markers.length() - 1];
    lastMarker = jvm::JArray<int>{first[0] + first[0] - second[0], -second[1] + first[1] + first[1]};
    firstMarker = jvm::JArray<int>{secondLast[0] + secondLast[0] - last[0], -last[1] - -secondLast[1] + secondLast[1]};
}

void TextureOpCurve::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode != 0) {
        return;
    }
    interpolationMode = buf->g1();
    markers = jvm::newArray2D<int>(buf->g1(), 2);
    for (int i = 0; i < markers.length(); i++) {
        markers[i][0] = buf->g2();
        markers[i][1] = buf->g2();
    }
}

jvm::JArray<int> TextureOpCurve::getMarker(int index) {
    if (index >= 0) {
        return index >= markers.length() ? firstMarker : markers[index];
    } else {
        return lastMarker;
    }
}

} // namespace rt4
