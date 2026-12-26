#ifndef RT4_PICTUREOPS_H
#define RT4_PICTUREOPS_H

#include "core/Array.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

// The texture operations that draw a picture.
class PictureOp : public TextureOp {
public:
    struct Picture {
        Array<int> pixels;  // missing if it can't be had (yet)
        int width = 0, height = 0;
    };

    void end() override;

protected:
    PictureOp() : TextureOp(0, false) {}

    virtual Picture load() = 0;
    virtual int sourceX(int x) const;  // stretched to the texture's size
    virtual int sourceRow(int y) const;  // where it starts in the pixels
    void draw(int y, int* const out[3]) override;

    Picture picture;
};

class SpriteOp : public PictureOp {
public:
    void decode(int parameter, Buffer& data) override;
    int getSpriteId() const override { return spriteId_; }

protected:
    Picture load() override;

private:
    int spriteId_ = -1;
};

// Repeated in its own size
class TiledSpriteOp : public SpriteOp {
protected:
    int sourceX(int x) const override;
    int sourceRow(int y) const override;
};

// Another texture
class TexturePictureOp : public PictureOp {
public:
    void decode(int parameter, Buffer& data) override;
    int getTextureId() const override { return textureId_; }

protected:
    Picture load() override;

private:
    int textureId_ = -1;
};

} // namespace rt4

#endif
