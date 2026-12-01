// rt4/TextureOp.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOp.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOp -------------------------------------------------------------

jvm::JArray<jint> TextureOp::COSINE;
jvm::JArray<jint> TextureOp::SINE;

// client!j.<init> (IZ)V
TextureOp::TextureOp(jint inputCount, jboolean monochrome) {
    this->inputs = jvm::JArray<jvm::Ref<TextureOp> >(inputCount);
    this->monochrome = monochrome;
}

TextureOp::~TextureOp() {
}

// client!al.b (B)V
void TextureOp::createTrigonometryTables() {
    if (TextureOp::SINE != nullptr && TextureOp::COSINE != nullptr) {
        return;
    }
    TextureOp::SINE = jvm::JArray<jint>(256);
    TextureOp::COSINE = jvm::JArray<jint>(256);
    for (jint i = 0; i < 256; i++) {
        jdouble radians = (jdouble)i / 255.0 * 6.283185307179586;
        TextureOp::SINE[i] = jvm::d2i((std::sin(radians) * 4096.0));
        TextureOp::COSINE[i] = jvm::d2i((std::cos(radians) * 4096.0));
    }
}

// client!j.a (III)[I
jvm::JArray<jint> TextureOp::getChildMonochromeOutput(jint inputIndex, jint row) {
    return this->inputs[inputIndex]->monochrome ? this->inputs[inputIndex]->getMonochromeOutput(row) : this->inputs[inputIndex]->getColorOutput(row)[0];
}

// client!j.a (IB)[I
jvm::JArray<jint> TextureOp::getMonochromeOutput(jint row) {
    throw jvm::IllegalStateException(jvm::String("This operation does not have a monochrome output"));
}

// client!j.d (B)I
jint TextureOp::getRequiredTextureId() {
    return -1;
}

// client!j.a (ILclient!wa;Z)V
void TextureOp::decode(jint opcode, jvm::Ref<Buffer> buf) {
}

// client!j.e (I)V
void TextureOp::postDecode() {
}

// client!j.f (I)I
jint TextureOp::getRequiredSpriteId() {
    return -1;
}

// client!j.b (III)V
void TextureOp::allocateImageCache(jint width, jint height) {
    jint effectiveHeight = this->cacheHeight == 255 ? width : this->cacheHeight;
    if (this->monochrome) {
        this->monochromeImageCache = jvm::jnew<ColorImageCache>(effectiveHeight, width, height);
    } else {
        this->colorImageCache = jvm::jnew<MonochromeImageCache>(effectiveHeight, width, height);
    }
}

// client!j.e (B)V
void TextureOp::clearImageCache() {
    if (this->monochrome) {
        this->monochromeImageCache->clear();
        this->monochromeImageCache = nullptr;
    } else {
        this->colorImageCache->clear();
        this->colorImageCache = nullptr;
    }
}

// client!j.a (IIB)[[I
jvm::JArray<jvm::JArray<jint> > TextureOp::getChildColorOutput(jint row, jint inputIndex) {
    if (this->inputs[inputIndex]->monochrome) {
        jvm::JArray<jint> mono = this->inputs[inputIndex]->getMonochromeOutput(row);
        return jvm::JArray<jvm::JArray<jint> >{mono, mono, mono};
    } else {
        return this->inputs[inputIndex]->getColorOutput(row);
    }
}

// client!j.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOp::getColorOutput(jint row) {
    throw jvm::IllegalStateException(jvm::String("This operation does not have a colour output"));
}


} // namespace rt4
