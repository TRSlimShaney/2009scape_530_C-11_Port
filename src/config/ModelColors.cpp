#include "config/ModelColors.h"

#include "client/Client.h"
#include "core/Buffer.h"
#include "graphics/GlModel.h"
#include "graphics/RawModel.h"

namespace rt4 {

namespace {

void readPairs(Buffer& buffer, Array<int16_t>& from, Array<int16_t>& to) {
    const int count = buffer.g1();
    from = Array<int16_t>(count);
    to = Array<int16_t>(count);
    for (int i = 0; i < count; i++) {
        from[i] = (int16_t)buffer.g2();
        to[i] = (int16_t)buffer.g2();
    }
}

void retexture(Client&, RawModel& model, int16_t from, int16_t to) { model.retexture(from, to); }
void retexture(Client& client, GlModel& model, int16_t from, int16_t to) { model.retexture(client, from, to); }

template <typename ModelKind> void change(Client& client, ModelKind& model, const ModelColors& colors, int fromPalette) {
    const int count = colors.from ? colors.from.length() : 0, textures = colors.texturesFrom ? colors.texturesFrom.length() : 0;
    for (int i = 0; i < count; i++) {
        model.recolor(colors.from[i], i < fromPalette ? client.recolorPalette.at(colors.palette.at(i) & 0xFF) : colors.to[i]);
    }
    for (int i = 0; i < textures; i++) retexture(client, model, colors.texturesFrom.at(i), colors.texturesTo.at(i));
}

} // namespace

bool ModelColors::decodeField(int field, Buffer& buffer) {
    if (field == 40) {
        readPairs(buffer, from, to);
    } else if (field == 41) {
        readPairs(buffer, texturesFrom, texturesTo);
    } else if (field == 42) {
        palette = Array<int8_t>(buffer.g1());
        for (int8_t& color : palette) color = buffer.g1b();
    } else {
        return false;
    }
    return true;
}

void ModelColors::apply(Client& client, RawModel& model) const { change(client, model, *this, palette ? palette.length() : 0); }
void ModelColors::applyWithoutPalette(Client& client, RawModel& model) const { change(client, model, *this, 0); }
void ModelColors::applyWithoutPalette(Client& client, GlModel& model) const { change(client, model, *this, 0); }

} // namespace rt4
