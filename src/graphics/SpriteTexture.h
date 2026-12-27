#ifndef RT4_SPRITETEXTURE_H
#define RT4_SPRITETEXTURE_H

namespace rt4 {

class Client;

// The texture of a sprite, and a list of commands that draws it with its top left corner at 0, 0
class SpriteTexture {
    Client& client_;

public:
    const int width, height;  // a power of two at least the sprite's
    const float right, bottom;  // where the sprite ends in it

    // argb: spriteWidth by spriteHeight pixels, 0xAARRGGBB
    SpriteTexture(Client& client, const int* argb, int spriteWidth, int spriteHeight);
    ~SpriteTexture();
    SpriteTexture(const SpriteTexture&) = delete;
    SpriteTexture& operator=(const SpriteTexture&) = delete;

    void choose(bool smooth = false) const;  // for what is drawn next
    void chooseForMask() const;              // the same on the current texture unit, which is not the first
    void draw(int x, int y) const;           // x, y: its top left corner on the screen
    void drawList() const;

private:
    void setSmooth(bool smooth) const;

    int texture_, list_;
    const int context_, bytes_;
    mutable int smooth_ = -1;  // not set yet
};

} // namespace rt4

#endif
