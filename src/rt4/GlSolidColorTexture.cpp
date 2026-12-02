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
    RT4_NOT_PORTED("GlSolidColorTexture.<init>(int)");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        int[] temp = new int[1];
        gl.glGenTextures(1, temp, 0);
        this.textureId = temp[0];
        this.contextId = GlCleaner.contextId;
        GlRenderer.setTextureId(this.textureId);
        int rgb = Rasteriser.palette[hsl];
        byte[] bytes = new byte[]{(byte) (rgb >> 16), (byte) (rgb >> 8), (byte) rgb, -1};
        ByteBuffer buffer = ByteBuffer.wrap(bytes);
        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA, 1, 1, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, buffer);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
        GlCleaner.onCardTexture += buffer.limit() - this.textureSize;
        this.textureSize = buffer.limit();
    }
    */
}

GlSolidColorTexture::~GlSolidColorTexture() {
}

// client!sd.finalize ()V
void GlSolidColorTexture::finalize() {
    RT4_NOT_PORTED("GlSolidColorTexture.finalize()");
    /* Java:
    {
        if (this.textureId != -1) {
            GlCleaner.deleteTexture(this.textureId, this.textureSize, this.contextId);
            this.textureId = -1;
            this.textureSize = 0;
        }
        super.finalize();
    }
    */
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
