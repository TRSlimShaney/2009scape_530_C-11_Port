// rt4/GlSolidColorTexture.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlSolidColorTexture.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/MaterialManager.h"
#include "rt4/Rasteriser.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlSolidColorTexture ---------------------------------------------------

// client!sd.<init> (I)V
GlSolidColorTexture::GlSolidColorTexture(jint hsl) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<jint> temp = jvm::JArray<jint>(1);
    gl->glGenTextures(1, temp, 0);
    this->textureId = temp[0];
    this->contextId = GlCleaner::contextId;
    GlRenderer::setTextureId(this->textureId);
    jint rgb = Rasteriser::palette[hsl];
    jvm::JArray<jbyte> bytes = jvm::JArray<jbyte>{(jbyte)(rgb >> 16), (jbyte)(rgb >> 8), (jbyte)rgb, (jbyte)-1};
    jvm::Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(bytes);
    gl->glTexImage2D(3553, 0, 6408, 1, 1, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buffer));
    gl->glTexParameteri(3553, 10241, 9729);
    gl->glTexParameteri(3553, 10240, 9729);
    GlCleaner::onCardTexture += buffer->limit() - this->textureSize;
    this->textureSize = buffer->limit();
}

GlSolidColorTexture::~GlSolidColorTexture() {
    GlSolidColorTexture::finalize();   // Java ran finalize() when the object became unreachable
}

// client!sd.finalize ()V
void GlSolidColorTexture::finalize() {
    if (this->textureId != -1) {
        GlCleaner::deleteTexture(this->textureId, this->textureSize, this->contextId);
        this->textureId = -1;
        this->textureSize = 0;
    }
    (void)0;
}

// client!sd.g (B)V
void GlSolidColorTexture::bind() {
    jint flags = MaterialManager::getFlags();
    if ((flags & 0x1) == 0) {
        GlRenderer::setTextureId(this->textureId);
    }
    if ((flags & 0x2) == 0) {
        GlRenderer::setTextureCombineRgbMode(0);
    }
    if ((flags & 0x4) == 0) {
        GlRenderer::setTextureCombineAlphaMode(0);
    }
}


} // namespace rt4
