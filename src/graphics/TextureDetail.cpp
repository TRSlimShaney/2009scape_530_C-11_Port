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

TextureCache::Key key(Client& client, const Textures& from, int id, int size) {
    return TextureCache::Key{id, size, client.preferences.textureDetail, from.definitions().getChecksum(), from.sprites().getChecksum()};
}

} // namespace

struct TextureDetail::Hidden {
    // What is being prepared; begun again when any of the first three change.
    const Textures* textures = nullptr;
    int scale = 1;
    bool lowDetail = false;
    std::deque<int> left, absent;  // absent: not downloaded yet
    int count = 0;
};

namespace {

typedef TextureDetail::Hidden Hidden;

void restart(Client& client, Hidden& my, const Textures& from) {
    my.textures = &from;
    my.scale = client.preferences.textureDetail;
    my.lowDetail = from.isLowDetail();
    my.left.clear();
    my.absent.clear();
    for (int i = 0; i < from.count(); i++)
        if (from.info(i).exists) my.left.push_back(i);
    my.count = (int)my.left.size();
}

// False if the texture's files aren't there yet.
bool prepareOne(Client& client, Textures& from, int id) {
    const int size = from.getSize(id);
    const TextureCache::Key k = key(client, from, id, size);
    if (TextureCache::has(k)) return true;
    const Array<int8_t> data = from.definitions().fetchFile(id, 0);
    if (data == nullptr) return false;
    // one of its own: Textures keeps few, and those are the ones being drawn
    const Ref<GlTexture> texture = makeRef<GlTexture>(client, id, data);
    if (texture->mipmaps() != GlTexture::GENERATED) return true;
    if (!texture->isReady(from)) return false;
    TextureCache::make(k, texture->drawRgba(from, size), texture->repeatsX(), texture->repeatsY(), false);
    return true;
}

} // namespace

TextureDetail::TextureDetail(Client& client) : client_(client), hidden(new Hidden()) {}
TextureDetail::~TextureDetail() = default;

void TextureDetail::apply() {
    if (client_.preferences.textureDetail != 1) TextureCache::setFolder(UserFolder::path.empty() ? std::string() : UserFolder::path + "textures/");
    if (client_.rasteriser.textures != nullptr) client_.rasteriser.textures->clear();  // they are made again as they are next drawn
}

int TextureDetail::create(GlTexture& texture, int size, Textures& textures, Array<int8_t>& rgba) {
    const int scale = client_.preferences.textureDetail;
    if (scale == 1) return 1;
    const int levels = 4;
    std::shared_ptr<TextureCache::Job> job = texture.enlarging;
    texture.enlarging.reset();
    TextureCache::Images images;
    const TextureCache::Key k = key(client_, textures, texture.id, size);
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
    Hidden& my = *hidden;
    if (client_.preferences.textureDetail == 1 || client_.rasteriser.textures == nullptr) return false;
    Textures& from = *client_.rasteriser.textures;
    if (!from.definitions().isIndexReady() || !from.sprites().isIndexReady()) return false;
    if (my.textures != &from || my.scale != client_.preferences.textureDetail || my.lowDetail != from.isLowDetail()) restart(client_, my, from);
    const int64_t end = MonotonicClock::currentTimeMillis() + milliseconds;
    // enough to keep the threads busy, and no more in memory than that
    while (!my.left.empty() && TextureCache::unfinished() < TextureCache::threads() * 3) {
        const int id = my.left.front();
        my.left.pop_front();
        if (!prepareOne(client_, from, id)) my.absent.push_back(id);
        if (MonotonicClock::currentTimeMillis() >= end) break;
    }
    return !my.left.empty() || TextureCache::unfinished() > 0;
}

int TextureDetail::percentage() {
    Hidden& my = *hidden;
    if (my.count == 0) return 100;
    const int left = (int)(my.left.size() + my.absent.size()) + TextureCache::unfinished();
    return left >= my.count ? 0 : (my.count - left) * 100 / my.count;
}

void TextureDetail::frame() {
    Hidden& my = *hidden;
    if (!client_.gl.enabled || client_.preferences.textureDetail == 1) return;
    prepare(3);
    // asking for one that isn't there downloads it
    if (my.left.empty() && !my.absent.empty()) {
        my.left.push_back(my.absent.front());
        my.absent.pop_front();
    }
}

} // namespace rt4
