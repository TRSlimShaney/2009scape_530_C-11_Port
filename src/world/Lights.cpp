#include "world/Lights.h"

#include "client/Client.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

#include "config/Preferences.h"
#include "core/ErrorLog.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "platform/OpenGL.h"
#include "world/LightMesh.h"
#include "world/SceneGraph.h"
#include "world/SceneRenderer.h"
#include "world/Tile.h"

namespace rt4 {


namespace {

const int SIZE = SceneGraph::SIZE;
const int SLOTS = 4;
const GLenum FIRST_LIGHT = GL_LIGHT0 + 4;  // the first ones are the sun

typedef std::array<uint8_t, SLOTS> Few;  // places in Lights::all, counted from 1; 0 is none
Few s_reaching[4][SIZE][SIZE];           // the lamps that reach a tile

int s_cameraX, s_cameraY, s_cameraHeight;

// OpenGL's lights
Few s_lights;
bool s_isOn[SLOTS];

struct Area {
    int level, fromX, fromY, toX, toY;
    bool operator==(const Area& other) const {
        return level == other.level && fromX == other.fromX && fromY == other.fromY && toX == other.toX && toY == other.toY;
    }
};
const Area NOWHERE = {-1, -1, -1, -1, -1};
Area s_area = NOWHERE;  // what they were last picked for

void turnOff(int slot) {
    s_lights[slot] = 0;
    if (s_isOn[slot]) glDisable(FIRST_LIGHT + slot);
    s_isOn[slot] = false;
}

void turnOn(int slot, uint8_t which) {
    s_lights[slot] = which;
    const GLenum name = FIRST_LIGHT + slot;
    if (!s_isOn[slot]) glEnable(name);
    s_isOn[slot] = true;
    const Light& light = theClient().lights.all[which - 1];
    const int range = light.radius * 128 + 64;
    const float position[] = {(float)(light.x - s_cameraX), (float)(light.z - s_cameraHeight), (float)(light.y - s_cameraY), 1.0f};
    glLightf(name, GL_QUADRATIC_ATTENUATION, 1.0f / (float)(range * range));
    glLightfv(name, GL_DIFFUSE, light.diffuse);
    glLightfv(name, GL_POSITION, position);
}

bool has(const Few& few, uint8_t which) { return std::find(few.begin(), few.end(), which) != few.end(); }

bool isOnMap(int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE; }

} // namespace

void Lights::setup() {
    const float black[] = {0.0f, 0.0f, 0.0f, 1.0f};
    for (int slot = 0; slot < SLOTS; slot++) {
        glLightfv(FIRST_LIGHT + slot, GL_AMBIENT, black);
        glLightf(FIRST_LIGHT + slot, GL_LINEAR_ATTENUATION, 0.0f);
        glLightf(FIRST_LIGHT + slot, GL_CONSTANT_ATTENUATION, 0.0f);
        rt4::turnOff(slot);
    }
    s_area = NOWHERE;
}

void Lights::clear() {
    all.clear();
    std::memset(s_reaching, 0, sizeof s_reaching);
    s_lights.fill(0);
    s_area = NOWHERE;
}

void Lights::add(Light light) {
    if (all.size() < 255) all.push_back(std::move(light));
    else reportError("Number of lights added exceeds maximum!");
}

void Lights::build() {
    for (size_t i = 0; i < all.size(); i++) {
        const Light& light = all[i];
        for (int level = light.extendsDown ? 0 : light.level; level <= (light.extendsUp ? 3 : light.level); level++) {
            light.anyTile(0, SIZE, 0, SIZE, [&](int x, int y) {
                Few& here = s_reaching[level][x][y];
                uint8_t* const place = std::find(here.begin(), here.end(), 0);
                if (place != here.end()) *place = (uint8_t)(i + 1);
                return false;
            });
        }
    }
}

void Lights::animate(int cycle, bool isStill) {
    for (Light& light : all) light.animate(cycle, isStill);
    s_area = NOWHERE;
}

void Lights::setCamera(int x, int y, int height) {
    s_cameraX = x;
    s_cameraY = y;
    s_cameraHeight = height;
}

void Lights::shineOn(int level, int fromX, int fromY, int toX, int toY) {
    const Area area = {level, fromX, fromY, toX, toY};
    if (!theClient().preferences.highDetailLighting || area == s_area) return;
    s_area = area;
    // Lights that are on already stay in their place.
    bool isKept[SLOTS] = {};
    Few added;
    int addedCount = 0, count = 0;
    for (int x = fromX; x <= toX && count < SLOTS; x++) {
        for (int y = fromY; y <= toY && count < SLOTS; y++) {
            for (const uint8_t which : s_reaching[level][x][y]) {
                if (which == 0 || count == SLOTS) break;
                const int slot = (int)(std::find(s_lights.begin(), s_lights.end(), which) - s_lights.begin());
                if (slot < SLOTS) {
                    if (isKept[slot]) continue;
                    isKept[slot] = true;
                } else {
                    if (std::find(added.begin(), added.begin() + addedCount, which) != added.begin() + addedCount) continue;
                    added[addedCount++] = which;
                }
                count++;
            }
        }
    }
    int next = 0;
    for (int slot = 0; slot < SLOTS; slot++) {
        if (isKept[slot]) continue;
        if (next < addedCount) turnOn(slot, added[next++]);
        else rt4::turnOff(slot);
    }
}

void Lights::keepThoseAt(int level, int x, int y, int otherX, int otherY) {
    if (!theClient().preferences.highDetailLighting) return;
    const Few none = {{}};
    const Few &here = isOnMap(x, y) ? s_reaching[level][x][y] : none, &there = isOnMap(otherX, otherY) ? s_reaching[level][otherX][otherY] : none;
    for (int slot = 0; slot < SLOTS; slot++) {
        if (s_lights[slot] == 0 || (!has(here, s_lights[slot]) && !has(there, s_lights[slot]))) rt4::turnOff(slot);
    }
}

void Lights::turnOff() {
    for (int slot = 0; slot < SLOTS; slot++) rt4::turnOff(slot);
}

void Lights::drawOnGround() {
    if (!theClient().preferences.highDetailLighting) return;
    Materials::clear();
    theClient().gl.setColorCombine(GL_MODULATE);
    theClient().gl.resetTextureMatrix();
    theClient().gl.setTextureId(theClient().gl.defaultTextureId);
    glDepthMask(false);
    theClient().gl.setLightingEnabled(false);
    glBlendFunc(GL_DST_COLOR, GL_ONE);
    const float noFog[4] = {};
    glFogfv(GL_FOG_COLOR, noFog);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_ALPHA);
    for (const Light& light : all) {
        if (light.mesh == nullptr) continue;
        const int level = light.onBridge ? light.level - 1 : light.level;
        const bool isSeen = light.anyTile(theClient().sceneRenderer.fromX, theClient().sceneRenderer.toX, theClient().sceneRenderer.fromY, theClient().sceneRenderer.toY, [&](int x, int y) {
            if (level < 0) return true;
            return theClient().sceneRenderer.isUntouched(SceneRenderer::indexOf(level, x, y));
        });
        if (!isSeen) continue;
        theClient().gl.setDepthLayer(201.5f - (float)light.level * 50.0f - 1.5f);
        const float brightness[] = {0.0f, 0.0f, 0.0f, light.brightness};
        glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, brightness);
        light.mesh->draw();
    }
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(true);
    theClient().atmosphere.resetFogColor();
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    theClient().gl.restoreLighting();
}

} // namespace rt4
