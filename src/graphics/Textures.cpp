#include "graphics/Textures.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "graphics/GlTexture.h"

namespace rt4 {

Textures::Textures(Client& client, Js5& definitions, Js5& infos, Js5& sprites, int capacity, bool lowDetail)
    : client_(client), definitions_(definitions), sprites_(sprites), lowDetail_(lowDetail) {
    setCapacity(capacity);
    Buffer data(infos.fetchFile(0, 0));
    infos_ = UniqueArray<TextureInfo>(data.g2());
    for (TextureInfo& info : infos_) info.exists = data.g1() == 1;
    // One value of all the textures after the other
    const auto each = [&](void (*read)(TextureInfo&, Buffer&)) {
        for (TextureInfo& info : infos_)
            if (info.exists) read(info, data);
    };
    each([](TextureInfo& info, Buffer& data) { info.repeating = data.g1() == 1; });
    each([](TextureInfo& info, Buffer& data) { info.opaque = data.g1() == 1; });
    each([](TextureInfo& info, Buffer& data) { info.small = data.g1() == 1; });
    each([](TextureInfo& info, Buffer& data) { info.flipped = data.g1() == 1; });
    each([](TextureInfo& info, Buffer& data) { info.light = data.g1(); });
    each([](TextureInfo& info, Buffer& data) { info.grayness = data.g1(); });
    each([](TextureInfo& info, Buffer& data) { info.material = (Materials::Type)data.g1(); });
    each([](TextureInfo& info, Buffer& data) { info.materialArgument = data.g1(); });
    each([](TextureInfo& info, Buffer& data) { info.averageColor = data.g2(); });
}

Textures::~Textures() = default;

const TextureInfo& Textures::info(int id) const {
    static const TextureInfo NONE;
    return id >= 0 && id < infos_.length() ? infos_[id] : NONE;
}

void Textures::setCapacity(int capacity) {
    textures_.reset(new ObjectCache<Ref<GlTexture>>(capacity));
    solidColors_.reset(new ObjectCache<Ref<SolidColorTexture>>(capacity));
}

void Textures::setLowDetail(bool lowDetail) {
    lowDetail_ = lowDetail;
    clear();
}

void Textures::clear() {
    textures_->clear();
    solidColors_->clear();
}

Ref<GlTexture> Textures::find(int id) {
    Ref<GlTexture> texture = textures_->get(id);
    if (texture != nullptr) return texture;
    const Array<int8_t> data = definitions_.fetchFile(id, 0);
    if (data == nullptr) return nullptr;
    texture = makeRef<GlTexture>(client_, id, data);
    textures_->put(texture, id);
    return texture;
}

bool Textures::prepareMedia(int id, const float* brightnesses, int count) {
    const Ref<GlTexture> texture = find(id);
    return texture != nullptr && texture->prepareMedia(*this, getSize(id), brightnesses, count);
}

bool Textures::isReady(int id) {
    const Ref<GlTexture> texture = find(id);
    return texture != nullptr && texture->isReady(*this);
}

Array<int> Textures::getPixels(int id) {
    const Ref<GlTexture> texture = find(id);
    return texture == nullptr ? Array<int>() : texture->getPixels(*this, getSize(id));
}

int Textures::source() { return (int)((uint32_t)definitions_.getChecksum() * 31u + (uint32_t)sprites_.getChecksum()); }

Texels Textures::getMovingPixels(int id, float brightness) {
    const Ref<GlTexture> texture = find(id);
    return texture == nullptr ? Texels() : texture->getMovingPixels(*this, getSize(id), brightness);
}

bool Textures::moves(int id) {
    const Ref<GlTexture> texture = find(id);
    return texture != nullptr && texture->moves();
}

void Textures::scroll(int time) {
    textures_->forEach([time, this](const Ref<GlTexture>& texture) { texture->scroll(client_, time); });
}

void Textures::bind(int id) {
    client_.materials.set(info(id).material, info(id).materialArgument);
    const Ref<GlTexture> texture = find(id);
    if (texture != nullptr && texture->bind(client_, *this, getSize(id))) return;
    Ref<SolidColorTexture> color = solidColors_->get(id);
    if (color == nullptr) {
        color = makeRef<SolidColorTexture>(client_, info(id).averageColor);
        solidColors_->put(color, id);
    }
    color->bind(client_);
}

} // namespace rt4
