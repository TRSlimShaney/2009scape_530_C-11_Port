// See TextureDetail.h.
#include "graphics/TextureDetail.h"

#include <deque>
#include "platform/Fsr.h"
#include "platform/TextureCache.h"
#include "cache/Js5.h"
#include "config/Preferences.h"
#include "core/Buffer.h"
#include "core/MonotonicClock.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTexture.h"
#include "graphics/Js5GlTextureProvider.h"
#include "graphics/Rasteriser.h"
#include "graphics/Texture.h"
#include "net/SignLink.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

namespace {

using platform::Fsr;
using platform::TextureCache;

const double BRIGHTNESS = 0.7;  // GlTexture::bind's

// What is being prepared; begun again when any of the first three change.
Js5GlTextureProvider* s_provider = nullptr;
int s_scale = 1;
bool s_lowDetail = false;
std::deque<int> s_left, s_absent;  // absent: not downloaded yet
int s_count = 0;

Ref<Js5GlTextureProvider> provider() {
    return Rasteriser::textureProvider == nullptr ? Ref<Js5GlTextureProvider>() : castRef<Js5GlTextureProvider>(Rasteriser::textureProvider);
}

TextureCache::Key key(const Js5GlTextureProvider& from, int id, int size) {
    return TextureCache::Key{id, size, Preferences::textureDetail, from.textureDefs->getChecksum(), from.sprites->getChecksum()};
}

void restart(const Ref<Js5GlTextureProvider>& from) {
    s_provider = from.get();
    s_scale = Preferences::textureDetail;
    s_lowDetail = from->lowDetail;
    s_left.clear();
    s_absent.clear();
    for (int i = 0; i < from->defined.length(); i++)
        if (from->defined[i]) s_left.push_back(i);
    s_count = (int)s_left.size();
}

// False if the texture's files aren't there yet.
bool prepareOne(const Ref<Js5GlTextureProvider>& from, int id) {
    const int size = from->isLowDetail(id) ? 64 : 128;
    const TextureCache::Key k = key(*from, id, size);
    if (TextureCache::has(k)) return true;
    Array<int8_t> data = from->textureDefs->fetchFile(id, 0);
    if (data == nullptr) return false;
    // one of its own: the provider keeps few, and those are the ones being drawn
    Ref<GlTexture> texture = makeRef<GlTexture>(makeRef<Buffer>(data));
    if (texture->mipmapMode != 2) return true;
    if (!texture->isReady(Ref<TextureProvider>(from), from->sprites)) return false;
    TextureCache::make(k, texture->texture->generateRgbaBytes(size, size, texture->mirrored, Ref<TextureProvider>(from), BRIGHTNESS, from->sprites),
                       texture->wrapS, texture->wrapT, false);
    return true;
}

} // namespace

void TextureDetail::apply() {
    if (Preferences::textureDetail != 1) TextureCache::setFolder(SignLink::homeDir.empty() ? std::string() : SignLink::homeDir + "textures/");
    if (provider() != nullptr) provider()->clear();  // they are made again as they are next drawn
}

int TextureDetail::create(GlTexture& texture, int size, const Ref<TextureProvider>& from, const Ref<Js5>& sprites, Array<int8_t>& rgba) {
    const int scale = Preferences::textureDetail;
    if (scale == 1) return 1;
    const int levels = 4;
    std::shared_ptr<TextureCache::Job> job = texture.enlarging;
    texture.enlarging.reset();
    TextureCache::Images images;
    const TextureCache::Key k = key(*castRef<Js5GlTextureProvider>(from), (int)texture.key, size);
    if (job && job->done && job->key.scale == scale && job->key.size == size) {
        images = job->images;
    } else if (!TextureCache::load(k, images)) {
        // drawn as it is until the larger image is there
        rgba = texture.texture->generateRgbaBytes(size, size, texture.mirrored, from, BRIGHTNESS, sprites);
        texture.enlarging = TextureCache::make(k, rgba, texture.wrapS, texture.wrapT, true);
        return 1;
    }
    Fsr::upload(GlRenderer::gl, images.own, size, levels, images.large, scale);
    return scale;
}

bool TextureDetail::finished(const GlTexture& texture) { return texture.enlarging && texture.enlarging->done; }

bool TextureDetail::prepare(int milliseconds) {
    if (Preferences::textureDetail == 1 || provider() == nullptr) return false;
    const Ref<Js5GlTextureProvider> from = provider();
    if (!from->textureDefs->isIndexReady() || !from->sprites->isIndexReady()) return false;
    if (s_provider != from.get() || s_scale != Preferences::textureDetail || s_lowDetail != from->lowDetail) restart(from);
    const int64_t end = MonotonicClock::currentTimeMillis() + milliseconds;
    // enough to keep the threads busy, and no more in memory than that
    while (!s_left.empty() && TextureCache::unfinished() < TextureCache::threads() * 3) {
        const int id = s_left.front();
        s_left.pop_front();
        if (!prepareOne(from, id)) s_absent.push_back(id);
        if (MonotonicClock::currentTimeMillis() >= end) break;
    }
    return !s_left.empty() || TextureCache::unfinished() > 0;
}

int TextureDetail::percentage() {
    if (s_count == 0) return 100;
    const int left = (int)(s_left.size() + s_absent.size()) + TextureCache::unfinished();
    return left >= s_count ? 0 : (s_count - left) * 100 / s_count;
}

void TextureDetail::frame() {
    if (!GlRenderer::enabled || Preferences::textureDetail == 1) return;
    prepare(3);
    // asking for one that isn't there downloads it
    if (s_left.empty() && !s_absent.empty()) {
        s_left.push_back(s_absent.front());
        s_absent.pop_front();
    }
}

} // namespace rt4
