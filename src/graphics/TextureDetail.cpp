// See TextureDetail.h.
#include "graphics/TextureDetail.h"

#include "client/Client.h"
#include <deque>
#include <memory>
#include <string>
#include "platform/Fsr.h"
#include "platform/TextureCache.h"
#include "cache/Js5.h"
#include "config/Preferences.h"
#include "core/MonotonicClock.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTexture.h"
#include "graphics/Textures.h"
#include "graphics/Rasteriser.h"
#include "cache/UserFolder.h"

namespace rt4 {

namespace {

using platform::Fsr;
using platform::TextureCache;

// What is being prepared; begun again when any of the first three change.
const Textures* s_textures = nullptr;
int s_scale = 1;
bool s_lowDetail = false;
std::deque<int> s_left, s_absent;  // absent: not downloaded yet
int s_count = 0;

TextureCache::Key key(const Textures& from, int id, int size) {
    return TextureCache::Key{id, size, theClient().preferences.textureDetail, from.definitions().getChecksum(), from.sprites().getChecksum()};
}

void restart(const Textures& from) {
    s_textures = &from;
    s_scale = theClient().preferences.textureDetail;
    s_lowDetail = from.isLowDetail();
    s_left.clear();
    s_absent.clear();
    for (int i = 0; i < from.count(); i++)
        if (from.info(i).exists) s_left.push_back(i);
    s_count = (int)s_left.size();
}

// False if the texture's files aren't there yet.
bool prepareOne(Textures& from, int id) {
    const int size = from.getSize(id);
    const TextureCache::Key k = key(from, id, size);
    if (TextureCache::has(k)) return true;
    const Array<int8_t> data = from.definitions().fetchFile(id, 0);
    if (data == nullptr) return false;
    // one of its own: Textures keeps few, and those are the ones being drawn
    const Ref<GlTexture> texture = makeRef<GlTexture>(id, data);
    if (texture->mipmaps() != GlTexture::GENERATED) return true;
    if (!texture->isReady(from)) return false;
    TextureCache::make(k, texture->drawRgba(from, size), texture->repeatsX(), texture->repeatsY(), false);
    return true;
}

} // namespace

void TextureDetail::apply() {
    if (theClient().preferences.textureDetail != 1) TextureCache::setFolder(UserFolder::path.empty() ? std::string() : UserFolder::path + "textures/");
    if (theClient().rasteriser.textures != nullptr) theClient().rasteriser.textures->clear();  // they are made again as they are next drawn
}

int TextureDetail::create(GlTexture& texture, int size, Textures& textures, Array<int8_t>& rgba) {
    const int scale = theClient().preferences.textureDetail;
    if (scale == 1) return 1;
    const int levels = 4;
    std::shared_ptr<TextureCache::Job> job = texture.enlarging;
    texture.enlarging.reset();
    TextureCache::Images images;
    const TextureCache::Key k = key(textures, texture.id, size);
    if (job && job->done && job->key.scale == scale && job->key.size == size) {
        images = job->images;
    } else if (!TextureCache::load(k, images)) {
        // drawn as it is until the larger image is there
        rgba = texture.drawRgba(textures, size);
        texture.enlarging = TextureCache::make(k, rgba, texture.repeatsX(), texture.repeatsY(), true);
        return 1;
    }
    Fsr::upload(images.own, size, levels, images.large, scale);
    return scale;
}

bool TextureDetail::finished(const GlTexture& texture) { return texture.enlarging && texture.enlarging->done; }

bool TextureDetail::prepare(int milliseconds) {
    if (theClient().preferences.textureDetail == 1 || theClient().rasteriser.textures == nullptr) return false;
    Textures& from = *theClient().rasteriser.textures;
    if (!from.definitions().isIndexReady() || !from.sprites().isIndexReady()) return false;
    if (s_textures != &from || s_scale != theClient().preferences.textureDetail || s_lowDetail != from.isLowDetail()) restart(from);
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
    if (!theClient().gl.enabled || theClient().preferences.textureDetail == 1) return;
    prepare(3);
    // asking for one that isn't there downloads it
    if (s_left.empty() && !s_absent.empty()) {
        s_left.push_back(s_absent.front());
        s_absent.pop_front();
    }
}

} // namespace rt4
