#include "graphics/Atmosphere.h"

#include <algorithm>
#include <iterator>

#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "graphics/SoftwareBlit.h"
#include "platform/OpenGL.h"

namespace rt4 {

Environment Atmosphere::environments[13][13];
float Atmosphere::lightPosition[4];
int Atmosphere::lightX;
int Atmosphere::lightZ;
int Atmosphere::lightColor = -1;
float Atmosphere::ambient;
float Atmosphere::sunlight = -1.0f;

namespace {

float s_backlight = -1.0f;
int s_mapLight[3];  // the direction of the light on the map
float s_fogColor[4];
int s_fogRgb = -1, s_fogDepth = -1;

const int FADE_LENGTH = 65536;
bool s_finishFade = true;
int s_faded = 0;
Environment none() {
    Environment environment;
    environment.lightColor = environment.fogColor = 0;
    environment.ambient = environment.sunlight = environment.backlight = 0.0f;
    return environment;
}
Environment s_from = none(), s_now = none(), s_to = none();

float withBrightness(float ambient, int brightness) { return ((float)brightness * 0.1f + 0.7f) * ambient; }

void colorTimes(int color, float factor, float* rgba) {
    for (int i = 0; i < 3; i++) rgba[i] = factor * ((float)((color >> (16 - i * 8)) & 0xFF) / 255.0f);
    rgba[3] = 1.0f;
}

} // namespace

void Atmosphere::setup() {
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_COLOR_MATERIAL);
    const float black[] = {0.0f, 0.0f, 0.0f, 1.0f};
    for (int light : {GL_LIGHT0, GL_LIGHT1}) {
        glLightfv(light, GL_AMBIENT, black);
        glEnable(light);
    }
    lightColor = -1;
    s_fogRgb = -1;
    const Environment day;
    setLight(day.lightColor, day.ambient, day.sunlight, day.backlight);
    aimLight(day.lightX, day.lightY, day.lightZ);
    setFog(day.fogColor, 0);
}

void Atmosphere::useDefault(int brightness) {
    const Environment day;
    setLight(day.lightColor, withBrightness(day.ambient, brightness), day.sunlight, day.sunlight);
    aimLight(day.lightX, day.lightY, day.lightZ);
    setFog(day.fogColor, 0);
    applyLightPosition();
}

void Atmosphere::clearEnvironments() {
    for (auto& column : environments) std::fill(std::begin(column), std::end(column), Environment());
}

void Atmosphere::finishFade() { s_finishFade = true; }

int Atmosphere::update(int delta, int chunkX, int chunkY, int brightness) {
    Environment to = environments[chunkX][chunkY];
    to.ambient = withBrightness(to.ambient, brightness);
    if (!Preferences::fogEnabled) to.fogDepth = 0;
    if (to.lightColor != s_to.lightColor || to.ambient != s_to.ambient || to.sunlight != s_to.sunlight || to.backlight != s_to.backlight
        || to.fogColor != s_to.fogColor || to.fogDepth != s_to.fogDepth) {
        s_from = s_now;
        s_to = to;
        s_faded = 0;
    }
    if (s_faded < FADE_LENGTH) {
        s_faded = s_finishFade ? FADE_LENGTH : std::min(s_faded + delta * 250, FADE_LENGTH);
        const int weight = s_faded >> 8, oldWeight = (FADE_LENGTH - s_faded) >> 8;
        const float part = (float)s_faded / 65536.0f, oldPart = (float)(FADE_LENGTH - s_faded) / 65536.0f;
        s_now.lightColor = blit::mix(s_to.lightColor, weight, s_from.lightColor, oldWeight);
        s_now.fogColor = blit::mix(s_to.fogColor, weight, s_from.fogColor, oldWeight);
        s_now.fogDepth = (weight * s_to.fogDepth + oldWeight * s_from.fogDepth) >> 8;
        s_now.ambient = oldPart * s_from.ambient + part * s_to.ambient;
        s_now.sunlight = oldPart * s_from.sunlight + part * s_to.sunlight;
        s_now.backlight = oldPart * s_from.backlight + part * s_to.backlight;
    }
    s_finishFade = false;
    setLight(s_now.lightColor, s_now.ambient, s_now.sunlight, s_now.backlight);
    setFog(s_now.fogColor, s_now.fogDepth);
    aimLight(s_mapLight[0], s_mapLight[1], s_mapLight[2]);
    applyLightPosition();
    return s_now.fogColor;
}

void Atmosphere::setLight(int color, float newAmbient, float newSunlight, float backlight) {
    if (lightColor == color && ambient == newAmbient && sunlight == newSunlight && s_backlight == backlight) return;
    lightColor = color;
    ambient = newAmbient;
    sunlight = newSunlight;
    s_backlight = backlight;
    float rgba[4];
    colorTimes(color, ambient, rgba);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, rgba);
    colorTimes(color, sunlight, rgba);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, rgba);
    colorTimes(color, -backlight, rgba);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, rgba);
}

void Atmosphere::setFog(int color, int depth) {
    if (s_fogRgb == color && s_fogDepth == depth) return;
    s_fogRgb = color;
    s_fogDepth = depth;
    colorTimes(color, 1.0f, s_fogColor);
    s_fogColor[3] = 0.0f;
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_DENSITY, 0.95f);
    glHint(GL_FOG_HINT, GL_FASTEST);
    const int start = GlobalConfig::VIEW_DISTANCE - truncToInt(GlobalConfig::VIEW_FADE_DISTANCE * 2.0f) - depth;
    glFogf(GL_FOG_START, (float)std::max(start, 50));
    glFogf(GL_FOG_END, (float)GlobalConfig::VIEW_DISTANCE - GlobalConfig::VIEW_FADE_DISTANCE);
    resetFogColor();
}

void Atmosphere::setLightPosition(int chunkX, int chunkY) {
    const Environment& environment = environments[chunkX][chunkY];
    s_mapLight[0] = environment.lightX;
    s_mapLight[1] = environment.lightY;
    s_mapLight[2] = environment.lightZ;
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
void Atmosphere::resetFogColor() { setFogColor(s_fogColor); }

} // namespace rt4
