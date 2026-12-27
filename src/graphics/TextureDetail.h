// Not in the original: the texture detail setting, which gives the HD renderer's textures larger images
// (platform::Fsr). Every texture is made once, ahead of time on threads of their own, kept on disk
// (platform::TextureCache) and only read after that.
#ifndef RT4_TEXTUREDETAIL_H
#define RT4_TEXTUREDETAIL_H

#include <memory>
#include <cstdint>

#include "core/Array.h"

namespace rt4 {

class Client;
class GlTexture;
class Textures;

class TextureDetail {
    Client& client_;

public:
    explicit TextureDetail(Client& client);
    ~TextureDetail();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only TextureDetail.cpp knows

    // After Preferences::read, and after a change to its setting: uses it from now on.
    void apply();

    // GlTexture::bind's image and mipmaps for the bound, empty texture. The scale it has them at: 1
    // if it did nothing. rgba is then the texture's own image if that was made on the way.
    int create(GlTexture& texture, int size, Textures& textures, Array<int8_t>& rgba);
    // Whether a texture drawn as it was has its larger image now.
    static bool finished(const GlTexture& texture);

    // Prepares textures for about this long, if the setting is on and they aren't yet. False when there
    // are none left but those whose files have yet to be downloaded.
    bool prepare(int milliseconds);
    // How far that is, 0 to 100.
    int percentage();
    // Once a frame: goes on preparing while the game runs.
    void frame();
};

} // namespace rt4

#endif
