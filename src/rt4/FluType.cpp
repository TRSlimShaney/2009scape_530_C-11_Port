// rt4/FluType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FluType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FluType ---------------------------------------------------------------

FluType::FluType() {
}

FluType::~FluType() {
}

// client!ni.a (IB)V
void FluType::rgbToHsl(jint rgb) {
    jdouble red = (jdouble)((rgb >> 16) & 0xFF) / 256.0;
    jdouble green = (jdouble)((rgb >> 8) & 0xFF) / 256.0;
    jdouble min_ = red;
    jdouble blue = (jdouble)(rgb & 0xFF) / 256.0;
    if (green < red) {
        min_ = green;
    }
    if (blue < min_) {
        min_ = blue;
    }
    jdouble max_ = red;
    jdouble hue = 0.0;
    if (green > red) {
        max_ = green;
    }
    if (blue > max_) {
        max_ = blue;
    }
    jdouble sat = 0.0;
    jdouble lum = (max_ + min_) / 2.0;
    if (min_ != max_) {
        if (lum < 0.5) {
            sat = (max_ - min_) / (max_ + min_);
        }
        if (max_ == red) {
            hue = (green - blue) / (-min_ + max_);
        } else if (green == max_) {
            hue = (blue - red) / (max_ - min_) + 2.0;
        } else if (blue == max_) {
            hue = (red - green) / (-min_ + max_) + 4.0;
        }
        if (lum >= 0.5) {
            sat = (max_ - min_) / ((2.0 - max_) - min_);
        }
    }
    if (lum > 0.5) {
        this->chroma = jvm::d2i((sat * (1.0 - lum) * 512.0));
    } else {
        this->chroma = jvm::d2i((sat * lum * 512.0));
    }
    if (this->chroma < 1) {
        this->chroma = 1;
    }
    this->saturation = jvm::d2i((sat * 256.0));
    this->lightness = jvm::d2i((lum * 256.0));
    if (this->lightness < 0) {
        this->lightness = 0;
    } else if (this->lightness > 255) {
        this->lightness = 255;
    }
    hue /= 6.0;
    this->weightedHue = jvm::d2i(((jdouble)this->chroma * hue));
    if (this->saturation < 0) {
        this->saturation = 0;
    } else if (this->saturation > 255) {
        this->saturation = 255;
    }
}

// client!ni.a (ILclient!wa;I)V
void FluType::decode(jint id, jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buffer, id);
    }
}

// client!ni.a (BILclient!wa;I)V
void FluType::decode(jint opcode, jvm::Ref<Buffer> buffer, jint id) {
    if (opcode == 1) {
        this->color = buffer->g3();
        this->rgbToHsl(this->color);
    } else if (opcode == 2) {
        this->texture = buffer->g2();
        if (this->texture == 65535) {
            this->texture = -1;
        }
    } else if (opcode == 3) {
        this->textureScale = buffer->g2();
    } else if (opcode == 4) {
        this->blockShadow = false;
    }
}


} // namespace rt4
