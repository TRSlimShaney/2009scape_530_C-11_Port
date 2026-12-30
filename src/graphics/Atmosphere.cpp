#include "graphics/Atmosphere.h"

#include "client/Client.h"
#include <algorithm>
#include <iterator>

#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "graphics/SoftwareBlit.h"
#include "platform/OpenGL.h"

namespace rt4 {

namespace {

const int FADE_LENGTH = 65536;
Environment none() {
    Environment environment;
    environment.lightColor = environment.fogColor = 0;
    environment.ambient = environment.sunlight = environment.backlight = 0.0f;
    return environment;
}

float withBrightness(float ambient, int brightness) { return ((float)brightness * 0.1f + 0.7f) * ambient; }

void colorTimes(int color, float factor, float* rgba) {
    for (int i = 0; i < 3; i++) rgba[i] = factor * ((float)((color >> (16 - i * 8)) & 0xFF) / 255.0f);
    rgba[3] = 1.0f;
}

} // namespace

struct Atmosphere::Hidden {
    float backlight = -1.0f;
    int mapLight[3];  // the direction of the light on the map
    float fogColor[4];
    int fogRgb = -1, fogDepth = -1, fogTiles = -1;
    bool finishFade = true;
    int faded = 0;
    Environment from = none(), now = none(), to = none();
};

namespace {

typedef Atmosphere::Hidden Hidden;

} // namespace

Atmosphere::Atmosphere(Client& client) : client_(client), hidden(new Hidden()) {}
Atmosphere::~Atmosphere() = default;

void Atmosphere::setup() {
    Hidden& my = *hidden;
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_COLOR_MATERIAL);
    const float black[] = {0.0f, 0.0f, 0.0f, 1.0f};
    for (int light : {GL_LIGHT0, GL_LIGHT1}) {
        glLightfv(light, GL_AMBIENT, black);
        glEnable(light);
    }
    lightColor = -1;
    my.fogRgb = -1;
    const Environment& day = ordinary;
    setLight(day.lightColor, day.ambient, day.sunlight, day.backlight);
    aimLight(day.lightX, day.lightY, day.lightZ);
    setFog(day.fogColor, 0);
}

void Atmosphere::useDefault(int brightness) {
    const Environment& day = ordinary;
    setLight(day.lightColor, withBrightness(day.ambient, brightness), day.sunlight, day.sunlight);
    aimLight(day.lightX, day.lightY, day.lightZ);
    setFog(day.fogColor, 0);
    applyLightPosition();
}

void Atmosphere::clearEnvironments() {
    for (auto& column : environments) std::fill(std::begin(column), std::end(column), ordinary);
}

void Atmosphere::finishFade() { Hidden& my = *hidden; my.finishFade = true; }

int Atmosphere::update(int delta, int chunkX, int chunkY, int brightness) {
    Hidden& my = *hidden;
    Environment to = environments[chunkX][chunkY];
    to.ambient = withBrightness(to.ambient, brightness);
    if (!client_.preferences.fogEnabled) to.fogDepth = 0;
    if (to.lightColor != my.to.lightColor || to.ambient != my.to.ambient || to.sunlight != my.to.sunlight || to.backlight != my.to.backlight
        || to.fogColor != my.to.fogColor || to.fogDepth != my.to.fogDepth) {
        my.from = my.now;
        my.to = to;
        my.faded = 0;
    }
    if (my.faded < FADE_LENGTH) {
        my.faded = my.finishFade ? FADE_LENGTH : std::min(my.faded + delta * 250, FADE_LENGTH);
        const int weight = my.faded >> 8, oldWeight = (FADE_LENGTH - my.faded) >> 8;
        const float part = (float)my.faded / 65536.0f, oldPart = (float)(FADE_LENGTH - my.faded) / 65536.0f;
        my.now.lightColor = blit::mix(my.to.lightColor, weight, my.from.lightColor, oldWeight);
        my.now.fogColor = blit::mix(my.to.fogColor, weight, my.from.fogColor, oldWeight);
        my.now.fogDepth = (weight * my.to.fogDepth + oldWeight * my.from.fogDepth) >> 8;
        my.now.ambient = oldPart * my.from.ambient + part * my.to.ambient;
        my.now.sunlight = oldPart * my.from.sunlight + part * my.to.sunlight;
        my.now.backlight = oldPart * my.from.backlight + part * my.to.backlight;
    }
    my.finishFade = false;
    setLight(my.now.lightColor, my.now.ambient, my.now.sunlight, my.now.backlight);
    setFog(my.now.fogColor, my.now.fogDepth);
    aimLight(my.mapLight[0], my.mapLight[1], my.mapLight[2]);
    applyLightPosition();
    return my.now.fogColor;
}

void Atmosphere::setLight(int color, float newAmbient, float newSunlight, float backlight) {
    Hidden& my = *hidden;
    if (lightColor == color && ambient == newAmbient && sunlight == newSunlight && my.backlight == backlight) return;
    lightColor = color;
    ambient = newAmbient;
    sunlight = newSunlight;
    my.backlight = backlight;
    float rgba[4];
    colorTimes(color, ambient, rgba);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, rgba);
    colorTimes(color, sunlight, rgba);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, rgba);
    colorTimes(color, -backlight, rgba);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, rgba);
}

void Atmosphere::setFog(int color, int depth) {
    Hidden& my = *hidden;
    const Preferences& preferences = client_.preferences;
    const int tiles = preferences.viewTiles();
    if (my.fogRgb == color && my.fogDepth == depth && my.fogTiles == tiles) return;
    my.fogRgb = color;
    my.fogDepth = depth;
    my.fogTiles = tiles;
    colorTimes(color, 1.0f, my.fogColor);
    my.fogColor[3] = 0.0f;
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_DENSITY, 0.95f);
    glHint(GL_FOG_HINT, GL_FASTEST);
    const int start = preferences.viewDistance() - truncToInt(preferences.viewFade() * 2.0f) - depth * tiles / GlobalConfig::TILE_DISTANCE;
    glFogf(GL_FOG_START, (float)std::max(start, 50));
    glFogf(GL_FOG_END, (float)preferences.viewDistance() - preferences.viewFade());
    resetFogColor();
}

void Atmosphere::setLightPosition(int chunkX, int chunkY) {
    Hidden& my = *hidden;
    const Environment& environment = environments[chunkX][chunkY];
    my.mapLight[0] = environment.lightX;
    my.mapLight[1] = environment.lightY;
    my.mapLight[2] = environment.lightZ;
    aimLight(environment.lightX, environment.lightY, environment.lightZ);
}

void Atmosphere::aimLight(int x, int y, int z) {
    lightPosition[0] = (float)x;
    lightPosition[1] = (float)y;
    lightPosition[2] = (float)z;
    lightX = truncToInt(lightPosition[0] * 256.0f / lightPosition[1]);
    lightZ = truncToInt(lightPosition[2] * 256.0f / lightPosition[1]);
}

void Atmosphere::applyLightPosition() {
    const float opposite[] = {-lightPosition[0], -lightPosition[1], -lightPosition[2], 0.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
    glLightfv(GL_LIGHT1, GL_POSITION, opposite);
}

void Atmosphere::setFogColor(const float* rgba) { glFogfv(GL_FOG_COLOR, rgba); }
void Atmosphere::resetFogColor() { Hidden& my = *hidden; setFogColor(my.fogColor); }

} // namespace rt4
