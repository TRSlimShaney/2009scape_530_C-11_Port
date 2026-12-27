#include "graphics/Materials.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <memory>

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

namespace rt4 {

bool NoiseTexture::hasDepth;
NoiseTexture MaterialState::ridges;
NoiseTexture MaterialState::streaks;
float MaterialState::cameraX;
float MaterialState::cameraY;
float MaterialState::cameraHeight;
float MaterialState::cameraPitch;
float MaterialState::cameraYaw;
float MaterialState::waterColor[4] = {0.073f, 0.169f, 0.24f, 1.0f};
int MaterialState::waterDepth = 128;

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
    void begin() override { setLit(false); }
    void end() override { setLit(true); }

private:
    static void setLit(bool lit) {
        if (Preferences::highDetailLighting) GlRenderer::setLightingEnabled(lit);
    }
};

std::unique_ptr<Material> s_materials[7];  // by type; none for NONE
Materials::Type s_type = Materials::NONE;
int s_argument = 0;
bool s_bottom = false;
bool s_depthOnUnit2 = false;  // else on unit 1

// Kept: they take a while to make.
Array<int8_t> s_ridges, s_streaks;

NoiseTexture uploadNoise(const Array<int8_t>& noise) {
    NoiseTexture made;
    const auto filter = [](GLenum target) {
        glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    };
    if (NoiseTexture::hasDepth) {
        made.volume = platform::OpenGl::newTexture();
        glBindTexture(GL_TEXTURE_3D, made.volume);
        glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE_ALPHA, SIZE, SIZE, SIZE, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, noise.data());
        filter(GL_TEXTURE_3D);
    } else {
        for (int i = 0; i < SIZE; i++) {
            made.pictures.push_back(platform::OpenGl::newTexture());
            GlRenderer::setTextureId(made.pictures.back());
            glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, SIZE, SIZE, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, noise.data() + i * SIZE * SIZE * 2);
            filter(GL_TEXTURE_2D);
        }
    }
    GlCleaner::onCardTexture += noise.length() * 2;
    return made;
}

// After a change to something else the material depends on
void updateIf(Materials::Type type) {
    if (s_type == type) s_materials[type]->setArgument(s_argument);
}

} // namespace

void Materials::prepareNoise() {
    if (s_ridges == nullptr) s_ridges = NoiseVolumes::makeRidges();
    if (s_streaks == nullptr) s_streaks = NoiseVolumes::makeStreaks();
}

void Materials::load() {
    prepareNoise();
    NoiseTexture::hasDepth = GlRenderer::extTexture3dSupported;
    MaterialState::ridges = uploadNoise(s_ridges);
    MaterialState::streaks = uploadNoise(s_streaks);
    s_depthOnUnit2 = GlRenderer::maxTextureUnits > 2 && NoiseTexture::hasDepth;
    s_materials[SPECULAR] = makeSpecularMaterial();
    s_materials[LIQUID] = makeLiquidMaterial();
    s_materials[UNDERWATER] = makeUnderwaterMaterial();
    s_materials[WATER] = makeWaterMaterial();
    s_materials[WATERFALL] = makeWaterfallMaterial();
    s_materials[UNLIT].reset(new UnlitMaterial());
}

// OpenGL's own go with the context.
void Materials::unload() {
    for (std::unique_ptr<Material>& material : s_materials) material.reset();
    s_type = NONE;
    s_bottom = false;
}

void Materials::set(Type type, int argument) {
    if (type == WATER && !Preferences::highWaterDetail) {
        type = LIQUID;
        argument = 2;
    }
    if (type == s_type) {
        if (type == NONE || argument == s_argument) return;
    } else {
        if (s_bottom) return;
        if (s_type != NONE) s_materials[s_type]->end();
        if (type != NONE) s_materials[type]->begin();
        s_type = type;
    }
    s_argument = argument;
    if (type != NONE) s_materials[type]->setArgument(argument);
}

int Materials::replaced() { return s_type == NONE ? 0 : s_materials[s_type]->replaced(); }

void Materials::beginBottom() {
    set(UNDERWATER, -1);
    s_bottom = true;
    glClientActiveTexture(depthTextureUnit());
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

void Materials::endBottom() {
    s_bottom = false;
    clear();
}

int Materials::depthTextureUnit() { return s_depthOnUnit2 ? GL_TEXTURE2 : GL_TEXTURE1; }

void Materials::disableDepthCoordinates() {
    glClientActiveTexture(depthTextureUnit());
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

void Materials::darkenSurface() {
    glDisableClientState(GL_COLOR_ARRAY);
    GlRenderer::setLightingEnabled(false);
    glDisable(GL_DEPTH_TEST);
    glPushAttrib(GL_FOG_BIT);
    glFogf(GL_FOG_START, (float)GlobalConfig::VIEW_DISTANCE - (GlobalConfig::VIEW_FADE_DISTANCE * 2.0f));
    GlRenderer::disableDepthMask();
    const float light = (Atmosphere::ambient + Atmosphere::sunlight) * 0.58823526f;
    for (const Owned<GlTile>& tile : theClient().scene.surface.meshes[0]) {
        if (tile->texture < 0 || Rasteriser::textures->info(tile->texture).material != WATER) continue;
        float color[4];
        for (int i = 0; i < 3; i++) {
            const int shift = 16 - i * 8;
            color[i] = light * (tile->underwaterColor >> shift & 0xFF) / 255.0f * ((Atmosphere::lightColor >> shift & 0xFF) / 255.0f);
        }
        color[3] = 1.0f;
        glColor4fv(color);
        tile->renderTiles(201.5f - (tile->blend ? 1.0f : 0.5f), true);
    }
    glEnableClientState(GL_COLOR_ARRAY);
    GlRenderer::restoreLighting();
    glEnable(GL_DEPTH_TEST);
    glPopAttrib();
    GlRenderer::enableDepthMask();
}

void Materials::setCamera(double pitch, double yaw, double x, double y, double height) {
    MaterialState::cameraPitch = (float)pitch;
    MaterialState::cameraYaw = (float)yaw;
    MaterialState::cameraX = (float)x;
    MaterialState::cameraY = (float)y;
    MaterialState::cameraHeight = (float)height;
}

void Materials::setWaterColor(int rgb) {
    for (int i = 0; i < 3; i++) MaterialState::waterColor[i] = (float)((rgb >> (16 - i * 8)) & 0xFF) / 255.0f;
    updateIf(UNDERWATER);
    updateIf(WATER);
}

void Materials::setWaterDepth(int depth) {
    MaterialState::waterDepth = depth;
    updateIf(UNDERWATER);
    updateIf(WATER);
}

void Materials::getWaterFogColor(float rgba[4]) {
    const float light = (Atmosphere::ambient + Atmosphere::sunlight) * 0.58823526f;
    for (int i = 0; i < 3; i++) rgba[i] = MaterialState::waterColor[i] * ((Atmosphere::lightColor >> (16 - i * 8) & 0xFF) / 255.0f) * light;
    rgba[3] = 1.0f;
}

} // namespace rt4
