// rt4/GlIndexedSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlIndexedSprite.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/IntUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlIndexedSprite -------------------------------------------------------

// client!oh.<init> (IIIIII[B[I)V
GlIndexedSprite::GlIndexedSprite(jint innerWidth, jint innerHeight, jint offsetX, jint offsetY, jint width, jint height, jvm::JArray<jbyte> pixels, jvm::JArray<jint> palette) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = offsetX;
    this->yOffset = offsetY;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
    this->pallet = palette;
    this->uploadPixels(pixels, palette);
    this->compileDisplayList();
}

GlIndexedSprite::~GlIndexedSprite() {
}

// client!oh.a ([B[I)V
void GlIndexedSprite::uploadPixels(jvm::JArray<jbyte> pixels, jvm::JArray<jint> palette) {
    RT4_NOT_PORTED("GlIndexedSprite.uploadPixels(byte[], int[])");
    /* Java:
    {
        this.powerOfTwoWidth = IntUtils.clp2(this.width);
        this.powerOfTwoHeight = IntUtils.clp2(this.height);
        byte[] rgba = new byte[this.powerOfTwoWidth * this.powerOfTwoHeight * 4];
        int destIdx = 0;
        int srcIdx = 0;
        for (int y = 0; y < this.height; y++) {
            for (int x = 0; x < this.width; x++) {
                byte paletteIdx = pixels[srcIdx++];
                if (paletteIdx == 0) {
                    destIdx += 4;
                } else {
                    int color = palette[paletteIdx];
                    rgba[destIdx++] = (byte) (color >> 16);
                    rgba[destIdx++] = (byte) (color >> 8);
                    rgba[destIdx++] = (byte) color;
                    rgba[destIdx++] = -1;
                }
            }
            destIdx += (this.powerOfTwoWidth - this.width) * 4;
        }
        ByteBuffer buf = ByteBuffer.wrap(rgba);
        GL2 gl = GlRenderer.gl;
        if (this.textureId == -1) {
            int[] texIds = new int[1];
            gl.glGenTextures(1, texIds, 0);
            this.textureId = texIds[0];
            this.contextId = GlCleaner.contextId;
        }
        GlRenderer.setTextureId(this.textureId);
        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA, this.powerOfTwoWidth, this.powerOfTwoHeight, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, buf);
        GlCleaner.onCard2d += buf.limit() - this.textureDataSize;
        this.textureDataSize = buf.limit();
    }
    */
}

// client!oh.a (III)V
void GlIndexedSprite::renderAlpha(jint x, jint y, jint alpha) {
    RT4_NOT_PORTED("GlIndexedSprite.renderAlpha(int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DModulateAlt();
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setNearestFilter();
        gl.glColor4f(1.0F, 1.0F, 1.0F, (float) alpha / 256.0F);
        gl.glTranslatef((float) drawX, (float) (GlRenderer.canvasHeight - drawY), 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!oh.b (I)V
void GlIndexedSprite::setNearestFilter() {
    RT4_NOT_PORTED("GlIndexedSprite.setNearestFilter()");
    /* Java:
    {
        if (this.filterMode != 1) {
            this.filterMode = 1;
            GL2 gl = GlRenderer.gl;
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_NEAREST);
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_NEAREST);
        }
    }
    */
}

// client!oh.a (II)V
void GlIndexedSprite::renderTransparent(jint x, jint y) {
    RT4_NOT_PORTED("GlIndexedSprite.renderTransparent(int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setNearestFilter();
        gl.glTranslatef((float) drawX, (float) (GlRenderer.canvasHeight - drawY), 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!oh.finalize ()V
void GlIndexedSprite::finalize() {
    RT4_NOT_PORTED("GlIndexedSprite.finalize()");
    /* Java:
    {
        if (this.textureId != -1) {
            GlCleaner.deleteTexture2d(this.textureId, this.textureDataSize, this.contextId);
            this.textureId = -1;
            this.textureDataSize = 0;
        }
        if (this.displayListId != -1) {
            GlCleaner.deleteList(this.displayListId, this.contextId);
            this.displayListId = -1;
        }
        super.finalize();
    }
    */
}

// client!oh.a ()V
void GlIndexedSprite::compileDisplayList() {
    RT4_NOT_PORTED("GlIndexedSprite.compileDisplayList()");
    /* Java:
    {
        float maxU = (float) this.width / (float) this.powerOfTwoWidth;
        float maxV = (float) this.height / (float) this.powerOfTwoHeight;
        GL2 gl = GlRenderer.gl;
        if (this.displayListId == -1) {
            this.displayListId = gl.glGenLists(1);
            this.contextId = GlCleaner.contextId;
        }
        gl.glNewList(this.displayListId, GL2.GL_COMPILE);
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glTexCoord2f(maxU, 0.0F);
        gl.glVertex2f((float) this.width, 0.0F);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f(0.0F, 0.0F);
        gl.glTexCoord2f(0.0F, maxV);
        gl.glVertex2f(0.0F, (float) -this.height);
        gl.glTexCoord2f(maxU, maxV);
        gl.glVertex2f((float) this.width, (float) -this.height);
        gl.glEnd();
        gl.glEndList();
    }
    */
}


} // namespace rt4
