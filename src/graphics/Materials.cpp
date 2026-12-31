#include "graphics/Materials.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <memory>

#include "cache/MediaFiles.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Array.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "graphics/Material.h"
#include "graphics/NoiseVolumes.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"

#include "config/ConsoleProfile.h"

namespace rt4 {

void MaterialState::applyCamera() {
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(-cameraX, -cameraHeight, -cameraY);
}

namespace {

const int SIZE = NoiseTexture::SIZE;
static_assert(NoiseVolumes::SIZE == SIZE, "the noise's size");

class UnlitMaterial : public Material {
public:
    explicit UnlitMaterial(Client& client) : Material(client) {}

    void begin() override { setLit(client_, false); }
    void end() override { setLit(client_, true); }

private:
    static void setLit(Client& client, bool lit) {
        if (client.preferences.highDetailLighting) client.gl.setLightingEnabled(lit);
    }
};

NoiseTexture uploadNoise(Client& client, const Array<int8_t>& noise) {
    NoiseTexture made;
    const auto filter = [](GLenum target) {
        glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    };
    if (client.materialState.hasNoiseDepth) {
        made.volume = platform::OpenGl::newTexture();
        glBindTexture(GL_TEXTURE_3D, made.volume);
        glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE_ALPHA, SIZE, SIZE, SIZE, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, noise.data());
        filter(GL_TEXTURE_3D);
    } else {
        for (int i = 0; i < SIZE; i++) {
            made.pictures.push_back(platform::OpenGl::newTexture());
            client.gl.setTextureId(made.pictures.back());
            glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, SIZE, SIZE, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, noise.data() + i * SIZE * SIZE * 2);
            filter(GL_TEXTURE_2D);
        }
    }
    client.glCleaner.onCardTexture += noise.length() * 2;
    return made;
}

} // namespace

struct Materials::Hidden {
    std::unique_ptr<Material> materials[7];  // by type; none for NONE
    Materials::Type type = Materials::NONE;
    int argument = 0;
    bool bottom = false;
    bool depthOnUnit2 = false;  // else on unit 1
    // Kept: they take a while to make.
    Array<int8_t> ridges, streaks;
};

namespace {

typedef Materials::Hidden Hidden;

// After a change to something else the material depends on
void updateIf(Hidden& my, Materials::Type type) {
    if (my.type == type) my.materials[type]->setArgument(my.argument);
}

} // namespace

Materials::Materials(Client& client) : client_(client), hidden(new Hidden()) {}
Materials::~Materials() = default;

void Materials::prepareNoise() {
    Hidden& my = *hidden;
    const auto prepare = [this](Array<int8_t>& noise, int id, Array<int8_t> (*make)()) {
        if (noise != nullptr) return;
        noise = client_.mediaFiles.read(MediaFiles::TABLE, id, 0);
        if (noise != nullptr && noise.length() == SIZE * SIZE * SIZE * 2) return;
        noise = make();
        client_.mediaFiles.write(MediaFiles::TABLE, id, 0, noise.data(), noise.length());
    };
    prepare(my.ridges, MediaTables::RIDGES, NoiseVolumes::makeRidges);
    prepare(my.streaks, MediaTables::STREAKS, NoiseVolumes::makeStreaks);
}

void Materials::load() {
    Hidden& my = *hidden;
    prepareNoise();
    client_.materialState.hasNoiseDepth = client_.gl.extTexture3dSupported;
    client_.materialState.ridges = uploadNoise(client_, my.ridges);
    client_.materialState.streaks = uploadNoise(client_, my.streaks);
    if (ConsoleProfile::isOn()) my.ridges = my.streaks = nullptr;  // made again if need be
    my.depthOnUnit2 = client_.gl.maxTextureUnits > 2 && client_.materialState.hasNoiseDepth;
    my.materials[SPECULAR] = makeSpecularMaterial(client_);
    my.materials[LIQUID] = makeLiquidMaterial(client_);
    my.materials[UNDERWATER] = makeUnderwaterMaterial(client_);
    my.materials[WATER] = makeWaterMaterial(client_);
    my.materials[WATERFALL] = makeWaterfallMaterial(client_);
    my.materials[UNLIT].reset(new UnlitMaterial(client_));
}

// OpenGL's own go with the context.
void Materials::unload() {
    Hidden& my = *hidden;
    for (std::unique_ptr<Material>& material : my.materials) material.reset();
    my.type = NONE;
    my.bottom = false;
}

void Materials::set(Type type, int argument) {
    Hidden& my = *hidden;
    if (type == WATER && !client_.preferences.highWaterDetail) {
        type = LIQUID;
        argument = 2;
    }
    if (type == my.type) {
        if (type == NONE || argument == my.argument) return;
    } else {
        if (my.bottom) return;
        if (my.type != NONE) my.materials[my.type]->end();
        if (type != NONE) my.materials[type]->begin();
        my.type = type;
    }
    my.argument = argument;
    if (type != NONE) my.materials[type]->setArgument(argument);
}

int Materials::replaced() { Hidden& my = *hidden; return my.type == NONE ? 0 : my.materials[my.type]->replaced(); }

void Materials::beginBottom() {
    Hidden& my = *hidden;
    set(UNDERWATER, -1);
    my.bottom = true;
    glClientActiveTexture(depthTextureUnit());
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

void Materials::endBottom() {
    Hidden& my = *hidden;
    my.bottom = false;
    clear();
}

int Materials::depthTextureUnit() { Hidden& my = *hidden; return my.depthOnUnit2 ? GL_TEXTURE2 : GL_TEXTURE1; }

void Materials::disableDepthCoordinates() {
    glClientActiveTexture(depthTextureUnit());
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

void Materials::darkenSurface() {
    glDisableClientState(GL_COLOR_ARRAY);
    client_.gl.setLightingEnabled(false);
    glDisable(GL_DEPTH_TEST);
    glPushAttrib(GL_FOG_BIT);
    glFogf(GL_FOG_START, (float)client_.preferences.viewDistance() - (client_.preferences.viewFade() * 2.0f));
    client_.gl.disableDepthMask();
    const float light = (client_.atmosphere.ambient + client_.atmosphere.sunlight) * 0.58823526f;
    for (const Owned<GlTile>& tile : client_.scene.surface.meshes[0]) {
        if (tile->texture < 0 || client_.rasteriser.textures->info(tile->texture).material != WATER) continue;
        float color[4];
        for (int i = 0; i < 3; i++) {
            const int shift = 16 - i * 8;
            color[i] = light * (tile->underwaterColor >> shift & 0xFF) / 255.0f * ((client_.atmosphere.lightColor >> shift & 0xFF) / 255.0f);
        }
        color[3] = 1.0f;
        glColor4fv(color);
        tile->renderTiles(client_, 201.5f - (tile->blend ? 1.0f : 0.5f), true);
    }
    glEnableClientState(GL_COLOR_ARRAY);
    client_.gl.restoreLighting();
    glEnable(GL_DEPTH_TEST);
    glPopAttrib();
    client_.gl.enableDepthMask();
}

void Materials::setCamera(double pitch, double yaw, double x, double y, double height) {
    client_.materialState.cameraPitch = (float)pitch;
    client_.materialState.cameraYaw = (float)yaw;
    client_.materialState.cameraX = (float)x;
    client_.materialState.cameraY = (float)y;
    client_.materialState.cameraHeight = (float)height;
}

void Materials::setWaterColor(int rgb) {
    Hidden& my = *hidden;
    for (int i = 0; i < 3; i++) client_.materialState.waterColor[i] = (float)((rgb >> (16 - i * 8)) & 0xFF) / 255.0f;
    updateIf(my, UNDERWATER);
    updateIf(my, WATER);
}

void Materials::setWaterDepth(int depth) {
    Hidden& my = *hidden;
    client_.materialState.waterDepth = depth;
    updateIf(my, UNDERWATER);
    updateIf(my, WATER);
}

void Materials::getWaterFogColor(float rgba[4]) {
    const float light = (client_.atmosphere.ambient + client_.atmosphere.sunlight) * 0.58823526f;
    for (int i = 0; i < 3; i++) rgba[i] = client_.materialState.waterColor[i] * ((client_.atmosphere.lightColor >> (16 - i * 8) & 0xFF) / 255.0f) * light;
    rgba[3] = 1.0f;
}

} // namespace rt4
