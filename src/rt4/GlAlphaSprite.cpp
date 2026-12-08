// rt4/GlAlphaSprite.java -> C++11. Hand-ported.
#include "rt4/GlAlphaSprite.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/IntUtils.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlAlphaSprite ---------------------------------------------------------

// client!el.<init> (IIIIII[I)V
// (GlSprite's constructor uploads through this class's uploadPixels in Java: see GlSprite::Deferred)
GlAlphaSprite::GlAlphaSprite(jint width, jint height, jint offsetX, jint offsetY, jint innerWidth, jint innerHeight, jvm::JArray<jint> pixels)
    : GlSprite(Deferred(), width, height, offsetX, offsetY, innerWidth, innerHeight, pixels) {
    this->upload();
}

// client!el.<init> (Lclient!mm;)V
GlAlphaSprite::GlAlphaSprite(jvm::Ref<SoftwareSprite> sprite) : GlSprite(Deferred(), sprite) {
    this->upload();
}

GlAlphaSprite::~GlAlphaSprite() {
}

// client!el.a ([I)V
void GlAlphaSprite::uploadPixels(jvm::JArray<jint> pixels) {
    this->powerOfTwoWidth = IntUtils::clp2(this->width);
    this->powerOfTwoHeight = IntUtils::clp2(this->height);
    jvm::JArray<jbyte> rgba = jvm::JArray<jbyte>(this->powerOfTwoWidth * this->powerOfTwoHeight * 4);
    jint destIdx = 0;
    jint srcIdx = 0;
    jint rowPad = (this->powerOfTwoWidth - this->width) * 4;
    for (jint y = 0; y < this->height; y++) {
        for (jint x = 0; x < this->width; x++) {
            jint pixel = pixels[srcIdx++];
            if (pixel == 0) {
                destIdx += 4;
            } else {
                rgba[destIdx++] = (jbyte)(pixel >> 16);
                rgba[destIdx++] = (jbyte)(pixel >> 8);
                rgba[destIdx++] = (jbyte)pixel;
                rgba[destIdx++] = (jbyte)(pixel >> 24);
            }
        }
        destIdx += rowPad;
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buf = jext::java_nio_ByteBuffer::wrap(rgba);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->textureId == -1) {
        jvm::JArray<jint> texId = jvm::JArray<jint>(1);
        gl->glGenTextures(1, texId, 0);
        this->textureId = texId[0];
    }
    GlRenderer::setTextureId(this->textureId);
    gl->glTexImage2D(3553, 0, 6408, this->powerOfTwoWidth, this->powerOfTwoHeight, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buf));
    GlCleaner::onCard2d += buf->limit() - this->textureDataSize;
    this->textureDataSize = buf->limit();
}


} // namespace rt4
