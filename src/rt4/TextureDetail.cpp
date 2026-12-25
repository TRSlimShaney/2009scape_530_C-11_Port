// See TextureDetail.h.
#include "rt4/TextureDetail.h"

#include <deque>
#include "platform/Fsr.h"
#include "platform/TextureCache.h"
#include "rt4/Buffer.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlTexture.h"
#include "rt4/Js5.h"
#include "rt4/Js5GlTextureProvider.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Preferences.h"
#include "rt4/Rasteriser.h"
#include "rt4/SignLink.h"
#include "rt4/Texture.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

namespace {

using platform::Fsr;
using platform::TextureCache;

const jdouble BRIGHTNESS = 0.7;  // GlTexture::bind's

// What is being prepared; begun again when any of the first three change.
Js5GlTextureProvider* s_provider = nullptr;
jint s_scale = 1;
jboolean s_lowDetail = false;
std::deque<jint> s_left, s_absent;  // absent: not downloaded yet
jint s_count = 0;

jvm::Ref<Js5GlTextureProvider> provider() {
    return Rasteriser::textureProvider == nullptr ? jvm::Ref<Js5GlTextureProvider>() : jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider);
}

TextureCache::Key key(const Js5GlTextureProvider& from, jint id, jint size) {
    return TextureCache::Key{id, size, Preferences::textureDetail, from.textureDefs->getChecksum(), from.sprites->getChecksum()};
}

void restart(const jvm::Ref<Js5GlTextureProvider>& from) {
    s_provider = from.get();
    s_scale = Preferences::textureDetail;
    s_lowDetail = from->lowDetail;
    s_left.clear();
    s_absent.clear();
    for (jint i = 0; i < from->defined.length(); i++)
        if (from->defined[i]) s_left.push_back(i);
    s_count = (jint)s_left.size();
}

// False if the texture's files aren't there yet.
jboolean prepareOne(const jvm::Ref<Js5GlTextureProvider>& from, jint id) {
    const jint size = from->isLowDetail(id) ? 64 : 128;
    const TextureCache::Key k = key(*from, id, size);
    if (TextureCache::has(k)) return true;
    jvm::JArray<jbyte> data = from->textureDefs->fetchFile(id, 0);
    if (data == nullptr) return false;
    // one of its own: the provider keeps few, and those are the ones being drawn
    jvm::Ref<GlTexture> texture = jvm::jnew<GlTexture>(jvm::jnew<Buffer>(data));
    if (texture->mipmapMode != 2) return true;
    if (!texture->isReady(jvm::Ref<TextureProvider>(from), from->sprites)) return false;
    TextureCache::make(k, texture->texture->generateRgbaBytes(size, size, texture->mirrored, jvm::Ref<TextureProvider>(from), BRIGHTNESS, from->sprites),
                       texture->wrapS, texture->wrapT, false);
    return true;
}

} // namespace

void TextureDetail::apply() {
    if (Preferences::textureDetail != 1) TextureCache::setFolder(SignLink::homeDir.empty() ? std::string() : SignLink::homeDir + "textures/");
    if (provider() != nullptr) provider()->clear();  // they are made again as they are next drawn
}

jint TextureDetail::create(GlTexture& texture, jint size, const jvm::Ref<TextureProvider>& from, const jvm::Ref<Js5>& sprites, jvm::JArray<jbyte>& rgba) {
    const jint scale = Preferences::textureDetail;
    if (scale == 1) return 1;
    const jint levels = 4;
    std::shared_ptr<TextureCache::Job> job = texture.enlarging;
    texture.enlarging.reset();
    TextureCache::Images images;
    const TextureCache::Key k = key(*jvm::jcast<Js5GlTextureProvider>(from), (jint)texture.key, size);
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

jboolean TextureDetail::finished(const GlTexture& texture) { return texture.enlarging && texture.enlarging->done; }

jboolean TextureDetail::prepare(jint milliseconds) {
    if (Preferences::textureDetail == 1 || provider() == nullptr) return false;
    const jvm::Ref<Js5GlTextureProvider> from = provider();
    if (!from->textureDefs->isIndexReady() || !from->sprites->isIndexReady()) return false;
    if (s_provider != from.get() || s_scale != Preferences::textureDetail || s_lowDetail != from->lowDetail) restart(from);
    const jlong end = MonotonicClock::currentTimeMillis() + milliseconds;
    // enough to keep the threads busy, and no more in memory than that
    while (!s_left.empty() && TextureCache::unfinished() < TextureCache::threads() * 3) {
        const jint id = s_left.front();
        s_left.pop_front();
        if (!prepareOne(from, id)) s_absent.push_back(id);
        if (MonotonicClock::currentTimeMillis() >= end) break;
    }
    return !s_left.empty() || TextureCache::unfinished() > 0;
}

jint TextureDetail::percentage() {
    if (s_count == 0) return 100;
    const jint left = (jint)(s_left.size() + s_absent.size()) + TextureCache::unfinished();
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
