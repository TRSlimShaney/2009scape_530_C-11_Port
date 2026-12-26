#include "world/LightingManager.h"

#include "config/Preferences.h"
#include "graphics/FogManager.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "world/Light.h"
#include "world/LightMesh.h"
#include "world/Tile.h"
#include "jvm/JavaExternals.h"
#include "platform/OpenGL.h"

namespace rt4 {

Array<float> LightingManager::lightPositionTemp = Array<float>{0.0f, 0.0f, 0.0f, 1.0f};
int LightingManager::lightCount = 0;
Array<Ref<Light>> LightingManager::lights;
int LightingManager::visibleMaxY;
int LightingManager::visibleMaxX;
int LightingManager::visibleMinY;
int LightingManager::visibleMinX;
int LightingManager::minimapRenderedPlane = -1;
Array<int> LightingManager::candidateLightIndices;
int LightingManager::cachedStartTileY;
int LightingManager::cachedEndTileY;
Array<bool> LightingManager::enabledLights;
Array<Array<Array<int>>> LightingManager::lightGrid;
Array<int> LightingManager::activeLightIndices;
int LightingManager::cachedPlane;
int LightingManager::planeCount;
int LightingManager::cachedStartTileX;
Array<bool> LightingManager::lightSlotRetained;
int LightingManager::cachedEndTileX;
int LightingManager::length;
int LightingManager::width;
Array<Array<int>> LightingManager::STATIC_LIGHT_OVERRIDES = Array<Array<int>>{Array<int>{8005, 3063, 3046, 2}};

void LightingManager::updateLightsForWallPiece(int wallFlags, int cameraX, int cameraY, int cameraZ, int plane, int tileX, int tileY) {
    if (!Preferences::highDetailLighting) {
        return;
    }
    if (wallFlags == 1 && tileX > 0) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX - 1, tileY);
    } else if (wallFlags == 4 && tileX < width - 1) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX + 1, tileY);
    } else if (wallFlags == 8 && tileY > 0) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX, tileY - 1);
    } else if (wallFlags == 2 && tileY < length - 1) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX, tileY + 1);
    } else if (wallFlags == 16 && tileX > 0 && tileY < length - 1) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX - 1, tileY + 1);
    } else if (wallFlags == 32 && tileX < width - 1 && tileY < length - 1) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX + 1, tileY + 1);
    } else if (wallFlags == 128 && tileX > 0 && tileY > 0) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX - 1, tileY - 1);
    } else if (wallFlags == 64 && tileX < width - 1 && tileY > 0) {
        updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX + 1, tileY - 1);
    }
}

void LightingManager::addLight(Ref<Light> light) {
    if (lightCount >= 255) {
        jvm::println(jvm::String("Number of lights added exceeds maximum!"));
    } else {
        lights[lightCount++] = light;
    }
}

bool LightingManager::matchesStaticLightOverride(int regionId, int x, int y, int plane) {
    for (Array<int> override_ : STATIC_LIGHT_OVERRIDES) {
        if (override_[0] == regionId && override_[1] == x && override_[2] == y && override_[3] == plane) {
            return true;
        }
    }
    return false;
}

void LightingManager::resetActiveLights() {
    for (int i = 0; i < 4; i++) {
        activeLightIndices[i] = -1;
        disableLight(i);
    }
}

void LightingManager::updateLightsForRegion(int cameraX, int cameraY, int cameraZ, int plane, int startTileX, int startTileY, int endTileX, int endTileY) {
    if (!Preferences::highDetailLighting || (cachedPlane == plane && LightingManager::cachedStartTileX == startTileX && LightingManager::cachedStartTileY == startTileY && LightingManager::cachedEndTileX == endTileX && LightingManager::cachedEndTileY == endTileY)) {
        return;
    }
    int matchCount = 0;
    for (matchCount = 0; matchCount < 4; matchCount++) {
        lightSlotRetained[matchCount] = false;
    }
    matchCount = 0;
    int candidateCount = 0;
    int tileX = 0;
    int tileY = 0;
    for (tileX = startTileX; tileX <= endTileX; tileX++) {
        for (tileY = startTileY; tileY <= endTileY; tileY++) {
            {
                int packed = lightGrid[plane][tileX][tileY];
                while (true) {
                    while (true) {
                        while (true) {
                            {
                                if (packed == 0) {
                                    goto nextTileY_continue2;
                                }
                                int lightIdx = (packed & 0xFF) - 1;
                                packed = ushr(packed, 0x8);
                                int j = 0;
                                for (j = 0; j < candidateCount; j++) {
                                    if (lightIdx == candidateLightIndices[j]) {
                                        goto checkCandidate_continue3;
                                    }
                                }
                                for (j = 0; j < 4; j++) {
                                    if (lightIdx == activeLightIndices[j]) {
                                        if (!lightSlotRetained[j]) {
                                            lightSlotRetained[j] = true;
                                            matchCount++;
                                            if (matchCount == 4) {
                                                goto scanTiles_break1;
                                            }
                                        }
                                        goto checkCandidate_continue3;
                                    }
                                }
                                candidateLightIndices[candidateCount++] = lightIdx;
                                matchCount++;
                                if (matchCount == 4) {
                                    goto scanTiles_break1;
                                }
                            }
                            checkCandidate_continue3:;
                        }
                    }
                }
            }
            nextTileY_continue2:;
        }
    }
    scanTiles_break1:;
    for (tileX = 0; tileX < candidateCount; tileX++) {
        for (tileY = 0; tileY < 4; tileY++) {
            if (!lightSlotRetained[tileY]) {
                activeLightIndices[tileY] = candidateLightIndices[tileX];
                lightSlotRetained[tileY] = true;
                enableGlLight(tileY, lights[candidateLightIndices[tileX]], cameraX, cameraY, cameraZ);
                break;
            }
        }
    }
    for (tileX = 0; tileX < 4; tileX++) {
        if (!lightSlotRetained[tileX]) {
            activeLightIndices[tileX] = -1;
            disableLight(tileX);
        }
    }
    cachedPlane = plane;
    cachedStartTileX = startTileX;
    cachedStartTileY = startTileY;
    cachedEndTileX = endTileX;
    cachedEndTileY = endTileY;
}

void LightingManager::initLightGrid() {
    planeCount = 4;
    width = 104;
    length = 104;
    lightGrid = newArray3D<int>(planeCount, width, length);
}

void LightingManager::updateLightsForTile(int cameraX, int cameraY, int cameraZ, int plane, int tileX, int tileY) {
    if (!Preferences::highDetailLighting || (cachedPlane == plane && LightingManager::cachedStartTileX == tileX && LightingManager::cachedStartTileY == tileY && LightingManager::cachedEndTileX == tileX && LightingManager::cachedEndTileY == tileY)) {
        return;
    }
    int candidateCount = 0;
    for (candidateCount = 0; candidateCount < 4; candidateCount++) {
        lightSlotRetained[candidateCount] = false;
    }
    candidateCount = 0;
    int packed = lightGrid[plane][tileX][tileY];
    while (true) {
        int lightIdx = 0;
        int slot = 0;
        while (packed != 0) {
            {
                lightIdx = (packed & 0xFF) - 1;
                packed = ushr(packed, 0x8);
                for (slot = 0; slot < 4; slot++) {
                    if (lightIdx == activeLightIndices[slot]) {
                        lightSlotRetained[slot] = true;
                        goto checkLight_continue1;
                    }
                }
                candidateLightIndices[candidateCount++] = lightIdx;
            }
            checkLight_continue1:;
        }
        for (lightIdx = 0; lightIdx < candidateCount; lightIdx++) {
            for (slot = 0; slot < 4; slot++) {
                if (!lightSlotRetained[slot]) {
                    activeLightIndices[slot] = candidateLightIndices[lightIdx];
                    lightSlotRetained[slot] = true;
                    enableGlLight(slot, lights[candidateLightIndices[lightIdx]], cameraX, cameraY, cameraZ);
                    break;
                }
            }
        }
        for (lightIdx = 0; lightIdx < 4; lightIdx++) {
            if (!lightSlotRetained[lightIdx]) {
                activeLightIndices[lightIdx] = -1;
                disableLight(lightIdx);
            }
        }
        cachedPlane = plane;
        cachedStartTileX = tileX;
        cachedStartTileY = tileY;
        cachedEndTileX = tileX;
        cachedEndTileY = tileY;
        return;
    }
}

void LightingManager::updateAllLightAnimations(int cycle, bool reset) {
    for (int i = 0; i < lightCount; i++) {
        lights[i]->updateAnimation(reset, cycle);
    }
    cachedPlane = -1;
    cachedStartTileX = -1;
    cachedStartTileY = -1;
    cachedEndTileX = -1;
    cachedEndTileY = -1;
}

void LightingManager::buildLightGrid() {
    for (int i = 0; i < lightCount; i++) {
        Ref<Light> light = lights[i];
        int startLevel = light->level;
        if (light->extendsDown) {
            startLevel = 0;
        }
        int endLevel = light->level;
        if (light->extendsUp) {
            endLevel = 3;
        }
        for (int level = startLevel; level <= endLevel; level++) {
            int profileOffset = 0;
            int startRow = (light->y >> 7) - light->radius;
            if (startRow < 0) {
                profileOffset = -startRow;
                startRow = 0;
            }
            int endRow = (light->y >> 7) + light->radius;
            if (endRow > length - 1) {
                endRow = length - 1;
            }
            for (int row = startRow; row <= endRow; row++) {
                int16_t span = light->spanProfile[profileOffset++];
                int startCol = (light->x >> 7) + (span >> 8) - light->radius;
                int endCol = startCol + (span & 0xFF) - 1;
                if (startCol < 0) {
                    startCol = 0;
                }
                if (endCol > width - 1) {
                    endCol = width - 1;
                }
                for (int col = startCol; col <= endCol; col++) {
                    int packed = lightGrid[level][col][row];
                    if ((packed & 0xFF) == 0) {
                        lightGrid[level][col][row] = packed | (i + 1);
                    } else if ((packed & 0xFF00) == 0) {
                        lightGrid[level][col][row] = packed | ((i + 1) << 8);
                    } else if ((packed & 0xFF0000) == 0) {
                        lightGrid[level][col][row] = packed | ((i + 1) << 16);
                    } else if ((packed & -16777216) == 0) {
                        lightGrid[level][col][row] = packed | ((i + 1) << 24);
                    }
                }
            }
        }
    }
}

void LightingManager::disableLight(int i) {
    if (enabledLights[i]) {
        enabledLights[i] = false;
        int light = i + 16384 + 4;
        glDisable(light);
    }
}

void LightingManager::pruneInactiveLights(int plane, int tileX1, int tileY1, int tileX2, int tileY2) {
    if (!Preferences::highDetailLighting) {
        return;
    }
    for (int slot = 0; slot < 4; slot++) {
        {
            if (activeLightIndices[slot] != -1) {
                int packed = lightGrid[plane][tileX1][tileY1];
                int lightIdx = 0;
                while (packed != 0) {
                    lightIdx = (packed & 0xFF) - 1;
                    packed = ushr(packed, 0x8);
                    if (lightIdx == activeLightIndices[slot]) {
                        goto nextSlot_continue1;
                    }
                }
                packed = lightGrid[plane][tileX2][tileY2];
                while (packed != 0) {
                    lightIdx = (packed & 0xFF) - 1;
                    packed = ushr(packed, 0x8);
                    if (lightIdx == activeLightIndices[slot]) {
                        goto nextSlot_continue1;
                    }
                }
            }
            activeLightIndices[slot] = -1;
            disableLight(slot);
        }
        nextSlot_continue1:;
    }
}

void LightingManager::destroy() {
    lights = nullptr;
    activeLightIndices = nullptr;
    enabledLights = nullptr;
    candidateLightIndices = nullptr;
    lightSlotRetained = nullptr;
    lightGrid = nullptr;
}

void LightingManager::initGlLightParameters() {
    int i = 0;
    for (i = 0; i < 4; i++) {
        int glLightId = i + 16388;
        glLightfv(glLightId, GL_AMBIENT, Array<float>{0.0f, 0.0f, 0.0f, 1.0f}.data());
        glLightf(glLightId, GL_LINEAR_ATTENUATION, 0.0f);
        glLightf(glLightId, GL_CONSTANT_ATTENUATION, 0.0f);
    }
    for (i = 0; i < 4; i++) {
        activeLightIndices[i] = -1;
        disableLight(i);
    }
}

void LightingManager::allocateLightArrays() {
    lights = Array<Ref<Light>>(255);
    activeLightIndices = Array<int>(4);
    enabledLights = Array<bool>(4);
    candidateLightIndices = Array<int>(4);
    lightSlotRetained = Array<bool>(4);
    lightGrid = newArray3D<int>(planeCount, width, length);
}

void LightingManager::renderLightMeshes(int plane, int cycle, Array<Array<Array<Ref<Tile>>>> tiles) {
    if (!Preferences::highDetailLighting) {
        return;
    }
    MaterialManager::setMaterial(0, 0);
    GlRenderer::setTextureCombineRgbMode(0);
    GlRenderer::resetTextureMatrix();
    GlRenderer::setTextureId(GlRenderer::defaultTextureId);
    glDepthMask(false);
    GlRenderer::setLightingEnabled(false);
    glBlendFunc(GL_DST_COLOR, GL_ONE);
    glFogfv(GL_FOG_COLOR, Array<float>{0.0f, 0.0f, 0.0f, 0.0f}.data());
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_ALPHA);
    for (int i = 0; i < lightCount; i++) {
        {
            Ref<Light> light = lights[i];
            int effectiveLevel = light->level;
            if (light->onBridge) {
                effectiveLevel--;
            }
            if (light->mesh != nullptr) {
                int profileOffset = 0;
                int startRow = (light->y >> 7) - light->radius;
                int endRow = (light->y >> 7) + light->radius;
                if (endRow >= visibleMaxY) {
                    endRow = visibleMaxY - 1;
                }
                if (startRow < visibleMinY) {
                    profileOffset = visibleMinY - startRow;
                    startRow = visibleMinY;
                }
                for (int row = startRow; row <= endRow; row++) {
                    int16_t span = light->spanProfile[profileOffset++];
                    int startCol = (light->x >> 7) + (span >> 8) - light->radius;
                    int endCol = startCol + (span & 0xFF) - 1;
                    if (startCol < visibleMinX) {
                        startCol = visibleMinX;
                    }
                    if (endCol >= visibleMaxX) {
                        endCol = visibleMaxX - 1;
                    }
                    for (int col = startCol; col <= endCol; col++) {
                        Ref<Tile> tile = nullptr;
                        if (effectiveLevel >= 0) {
                            tile = tiles[effectiveLevel][col][row];
                        }
                        if ((effectiveLevel < 0) || (tile != nullptr && tile->visible)) {
                            GlRenderer::setDepthLayer(201.5f - (float)light->level * 50.0f - 1.5f);
                            glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, Array<float>{0.0f, 0.0f, 0.0f, light->alpha}.data());
                            light->mesh->draw();
                            goto nextLight_continue1;
                        }
                    }
                }
            }
        }
        nextLight_continue1:;
    }
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(true);
    glFogfv(GL_FOG_COLOR, FogManager::fogColor.data());
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    GlRenderer::restoreLighting();
}

void LightingManager::enableGlLight(int slot, Ref<Light> light, int cameraX, int cameraY, int cameraZ) {
    int glLightId = slot + 16384 + 4;
    if (!enabledLights[slot]) {
        glEnable(glLightId);
        enabledLights[slot] = true;
    }
    glLightf(glLightId, GL_QUADRATIC_ATTENUATION, light->quadraticAttenuation);
    glLightfv(glLightId, GL_DIFFUSE, light->diffuse.data());
    lightPositionTemp[0] = (float)(light->x - cameraX);
    lightPositionTemp[1] = (float)(light->z - cameraY);
    lightPositionTemp[2] = (float)(light->y - cameraZ);
    glLightfv(glLightId, GL_POSITION, lightPositionTemp.data());
}

void LightingManager::clearLightGrid() {
    lightCount = 0;
    for (int level = 0; level < planeCount; level++) {
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < length; y++) {
                lightGrid[level][x][y] = 0;
            }
        }
    }
}

} // namespace rt4
