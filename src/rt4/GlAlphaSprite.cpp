// rt4/GlAlphaSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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
GlAlphaSprite::GlAlphaSprite(jint width, jint height, jint offsetX, jint offsetY, jint innerWidth, jint innerHeight, jvm::JArray<jint> pixels) : GlSprite(width, height, offsetX, offsetY, innerWidth, innerHeight, pixels) {
}

// client!el.<init> (Lclient!mm;)V
GlAlphaSprite::GlAlphaSprite(jvm::Ref<SoftwareSprite> sprite) : GlSprite(sprite) {
}

GlAlphaSprite::~GlAlphaSprite() {
}

// client!el.a ([I)V
void GlAlphaSprite::uploadPixels(jvm::JArray<jint> pixels) {
    RT4_NOT_PORTED("GlAlphaSprite.uploadPixels(int[])");
    /* Java:
    {
        this.powerOfTwoWidth = IntUtils.clp2(this.width);
        this.powerOfTwoHeight = IntUtils.clp2(this.height);
        byte[] rgba = new byte[this.powerOfTwoWidth * this.powerOfTwoHeight * 4];
        int destIdx = 0;
        int srcIdx = 0;
        int rowPad = (this.powerOfTwoWidth - this.width) * 4;
        for (int y = 0; y < this.height; y++) {
            for (int x = 0; x < this.width; x++) {
                int pixel = pixels[srcIdx++];
                if (pixel == 0) {
                    destIdx += 4;
                } else {
                    rgba[destIdx++] = (byte) (pixel >> 16);
                    rgba[destIdx++] = (byte) (pixel >> 8);
                    rgba[destIdx++] = (byte) pixel;
                    rgba[destIdx++] = (byte) (pixel >> 24);
                }
            }
            destIdx += rowPad;
        }
        ByteBuffer buf = ByteBuffer.wrap(rgba);
        GL2 gl = GlRenderer.gl;
        if (this.textureId == -1) {
            int[] texId = new int[1];
            gl.glGenTextures(1, texId, 0);
            this.textureId = texId[0];
        }
        GlRenderer.setTextureId(this.textureId);
        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA, this.powerOfTwoWidth, this.powerOfTwoHeight, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, buf);
        GlCleaner.onCard2d += buf.limit() - this.textureDataSize;
        this.textureDataSize = buf.limit();
    }
    */
}


} // namespace rt4
