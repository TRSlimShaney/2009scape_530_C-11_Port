// rt4/TextureOpCurve.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpCurve --------------------------------------------------------

// client!wi.<init> ()V
TextureOpCurve::TextureOpCurve() : TextureOp(1, true) {
    this->lookupTable = jvm::JArray<jshort>(257);  // field initializer
}

TextureOpCurve::~TextureOpCurve() {
}

// client!wi.h (I)V
void TextureOpCurve::buildLookupTable() {
    jint mode = this->interpolationMode;
    jint markerIdx = 0;
    jint value = 0;
    jvm::JArray<jint> prev;
    jvm::JArray<jint> cur;
    jint t = 0;
    jint weight = 0;
    jint result = 0;
    jint nextVal = 0;
    if (mode == 2) {
        for (mode = 0; mode < 257; mode++) {
            value = mode << 4;
            for (markerIdx = 1; this->markers.length() - 1 > markerIdx && this->markers[markerIdx][0] <= value; markerIdx++) {
            }
            cur = this->markers[markerIdx];
            prev = this->markers[markerIdx - 1];
            t = this->getMarker(markerIdx - 2)[1];
            result = cur[1];
            weight = prev[1];
            jint diff = result - t;
            nextVal = this->getMarker(markerIdx + 1)[1];
            jint frac = jvm::idiv(((value - prev[0]) << 12), (cur[0] - prev[0]));
            jint a = nextVal + weight - result - t;
            jint fracSq = (frac * frac) >> 12;
            jint b = t - weight - a;
            jint c = (diff * frac) >> 12;
            jint bTerm = (fracSq * b) >> 12;
            jint aTerm = (fracSq * ((frac * a) >> 12)) >> 12;
            jint interp = weight + bTerm + aTerm + c;
            if (interp <= -32768) {
                interp = -32767;
            }
            if (interp >= 32768) {
                interp = 32767;
            }
            this->lookupTable[mode] = (jshort)interp;
        }
    } else if (mode == 1) {
        for (mode = 0; mode < 257; mode++) {
            value = mode << 4;
            for (markerIdx = 1; markerIdx < this->markers.length() - 1 && this->markers[markerIdx][0] <= value; markerIdx++) {
            }
            prev = this->markers[markerIdx - 1];
            cur = this->markers[markerIdx];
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
            this->lookupTable[mode] = (jshort)nextVal;
        }
    } else {
        for (mode = 0; mode < 257; mode++) {
            value = mode << 4;
            for (markerIdx = 1; this->markers.length() - 1 > markerIdx && this->markers[markerIdx][0] <= value; markerIdx++) {
            }
            cur = this->markers[markerIdx];
            prev = this->markers[markerIdx - 1];
            t = jvm::idiv(((value - prev[0]) << 12), (cur[0] - prev[0]));
            weight = 4096 - t;
            result = (cur[1] * t + weight * prev[1]) >> 12;
            if (result <= -32768) {
                result = -32767;
            }
            if (result >= 32768) {
                result = 32767;
            }
            this->lookupTable[mode] = (jshort)result;
        }
    }
}

// client!wi.a (IB)[I
jvm::JArray<jint> TextureOpCurve::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> input = this->getChildMonochromeOutput(0, row);
        for (jint i = 0; i < Texture::width; i++) {
            jint idx = input[i] >> 4;
            if (idx < 0) {
                idx = 0;
            }
            if (idx > 256) {
                idx = 256;
            }
            output[i] = (jint)this->lookupTable[idx];
        }
    }
    return output;
}

// client!wi.e (I)V
void TextureOpCurve::postDecode() {
    if (this->markers == nullptr) {
        this->markers = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{0, 0}, jvm::JArray<jint>{4096, 4096}};
    }
    if (this->markers.length() < 2) {
        throw jvm::RuntimeException(jvm::String("Curve operation requires at least two markers"));
    }
    if (this->interpolationMode == 2) {
        this->initExtrapolationMarkers();
    }
    TextureOp::createTrigonometryTables();
    this->buildLookupTable();
}

// client!wi.a (Z)V
void TextureOpCurve::initExtrapolationMarkers() {
    jvm::JArray<jint> first = this->markers[0];
    jvm::JArray<jint> second = this->markers[1];
    jvm::JArray<jint> secondLast = this->markers[this->markers.length() - 2];
    jvm::JArray<jint> last = this->markers[this->markers.length() - 1];
    this->lastMarker = jvm::JArray<jint>{first[0] + first[0] - second[0], -second[1] + first[1] + first[1]};
    this->firstMarker = jvm::JArray<jint>{secondLast[0] + secondLast[0] - last[0], -last[1] - -secondLast[1] + secondLast[1]};
}

// client!wi.a (ILclient!wa;Z)V
void TextureOpCurve::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode != 0) {
        return;
    }
    this->interpolationMode = buf->g1();
    this->markers = jvm::newArray2D<jint>(buf->g1(), 2);
    for (jint i = 0; i < this->markers.length(); i++) {
        this->markers[i][0] = buf->g2();
        this->markers[i][1] = buf->g2();
    }
}

// client!wi.a (BI)[I
jvm::JArray<jint> TextureOpCurve::getMarker(jint index) {
    if (index >= 0) {
        return index >= this->markers.length() ? this->firstMarker : this->markers[index];
    } else {
        return this->lastMarker;
    }
}


} // namespace rt4
