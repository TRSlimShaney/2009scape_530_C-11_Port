// Not in Java: the texture detail setting, which gives the HD renderer's textures larger images
// (platform::Fsr). Every texture is made once, ahead of time on threads of their own, kept on disk
// (platform::TextureCache) and only read after that.
#ifndef RT4_TEXTUREDETAIL_H
#define RT4_TEXTUREDETAIL_H

#include "jvm/jvm.h"

namespace rt4 {

class GlTexture;
class Js5;
class TextureProvider;

class TextureDetail {
public:
    // After Preferences::read, and after a change to its setting: uses it from now on.
    static void apply();

    // GlTexture::bind's image and mipmaps for the bound, empty texture. The scale it has them at: 1
    // if it did nothing. rgba is then the texture's own image if that was made on the way.
    static jint create(GlTexture& texture, jint size, const jvm::Ref<TextureProvider>& provider, const jvm::Ref<Js5>& sprites, jvm::JArray<jbyte>& rgba);
    // Whether a texture drawn as it was has its larger image now.
    static jboolean finished(const GlTexture& texture);

    // Prepares textures for about this long, if the setting is on and they aren't yet. False when there
    // are none left but those whose files have yet to be downloaded.
    static jboolean prepare(jint milliseconds);
    // How far that is, 0 to 100.
    static jint percentage();
    // Once a frame: goes on preparing while the game runs.
    static void frame();
};

} // namespace rt4

#endif
