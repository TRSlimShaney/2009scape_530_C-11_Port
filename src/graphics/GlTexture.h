#ifndef RT4_GLTEXTURE_H
#define RT4_GLTEXTURE_H

#include <cstdint>
#include <memory>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Object.h"
#include "graphics/Texels.h"
#include "graphics/Texture.h"
#include "platform/OpenGL.h"
#include "platform/TextureCache.h"

namespace rt4 {

class Client;
class Textures;

// A texture of OpenGL's, which goes when this does
class GlTextureHandle {
    Client& client_;

public:
    explicit GlTextureHandle(Client& client) : client_(client) {}
    ~GlTextureHandle() { reset(); }
    GlTextureHandle(const GlTextureHandle&) = delete;
    GlTextureHandle& operator=(const GlTextureHandle&) = delete;

    bool exists() const { return id_ != -1; }
    int id() const { return id_; }
    void create();
    void setBytes(int bytes);  // what it takes on the card, for GlCleaner
    void reset();

private:
    int id_ = -1, context_ = 0, bytes_ = 0;
};

// A texture of the game's, with its pixels for the software renderer or OpenGL. The sizes are 64 or 128.
class GlTexture : public Object {
public:
    enum Mipmaps { NO_MIPMAPS, DRAWN, GENERATED };  // drawn: anew for each size

    GlTexture(Client& client, int id, const Array<int8_t>& data);
    ~GlTexture() override;

    bool isReady(Textures& textures) const { return texture_->isReady(textures); }
    Array<int> getPixels(Textures& textures, int size) const;
    Texels getMovingPixels(Textures& textures, int size, float brightness);
    bool moves() const { return scrollX_ != 0 || scrollY_ != 0; }
    void scroll(Client& client, int time);
    bool bind(Client& client, Textures& textures, int size);  // false if it isn't ready
    Array<int8_t> drawRgba(Textures& textures, int size) const;

    bool prepareMedia(Textures& textures, int size, const float* brightnesses, int count);  // not in the original: for rt4-media

    const int id;
    std::shared_ptr<platform::TextureCache::Job> enlarging;  // not in the original: TextureDetail's
    bool repeatsX() const { return repeatsX_; }
    bool repeatsY() const { return repeatsY_; }
    Mipmaps mipmaps() const { return mipmaps_; }

private:
    void upload(Client& client, Textures& textures, int size);
    // Not in the original: as they are kept in MediaFiles. Null or without pixels if they aren't
    Texels keptPixels(Textures& textures, int size, float brightness) const;
    Texels keep(Textures& textures, int size, float brightness, const Array<int>& pixels) const;
    Array<int8_t> keptRgba(Textures& textures, int size) const;  // with the smaller ones after it, if they are drawn

    std::unique_ptr<Texture> texture_;
    bool blurred_, transposed_, repeatsX_, repeatsY_;
    int scrollX_, scrollY_;
    GLenum colorCombine_;
    Mipmaps mipmaps_;

    Texels moving_;  // for the software renderer
    float movingBrightness_ = 0.0f;
    bool wasReady_ = false;  // so that it isn't asked each time
    bool drawn_ = false;  // since the last scroll
    GlTextureHandle handle_;
};

// One color, for a texture that isn't there yet
class SolidColorTexture : public Object {
public:
    SolidColorTexture(Client& client, int hsl);
    void bind(Client& client) const;

private:
    GlTextureHandle handle_;
};

} // namespace rt4

#endif
