// rt4/LightingManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LightingManager.h"

#include "rt4/FogManager.h"
#include "rt4/GlRenderer.h"
#include "rt4/Light.h"
#include "rt4/MaterialManager.h"
#include "rt4/Preferences.h"
#include "rt4/Tile.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LightingManager -------------------------------------------------------

jvm::JArray<jfloat> LightingManager::lightPositionTemp;
jint LightingManager::lightCount = 0;
jvm::JArray<jvm::Ref<Light> > LightingManager::lights;
jint LightingManager::visibleMaxY;
jint LightingManager::visibleMaxX;
jint LightingManager::visibleMinY;
jint LightingManager::visibleMinX;
jint LightingManager::minimapRenderedPlane = -1;
jvm::JArray<jint> LightingManager::candidateLightIndices;
jint LightingManager::cachedStartTileY;
jint LightingManager::cachedEndTileY;
jvm::JArray<jboolean> LightingManager::enabledLights;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > LightingManager::lightGrid;
jvm::JArray<jint> LightingManager::activeLightIndices;
jint LightingManager::cachedPlane;
jint LightingManager::planeCount;
jint LightingManager::cachedStartTileX;
jvm::JArray<jboolean> LightingManager::lightSlotRetained;
jint LightingManager::cachedEndTileX;
jint LightingManager::length;
jint LightingManager::width;
jvm::JArray<jvm::JArray<jint> > LightingManager::STATIC_LIGHT_OVERRIDES;

LightingManager::LightingManager() {
}

LightingManager::~LightingManager() {
}

// client!jf.a (IIIIIII)V
void LightingManager::updateLightsForWallPiece(jint wallFlags, jint cameraX, jint cameraY, jint cameraZ, jint plane, jint tileX, jint tileY) {
    if (!Preferences::highDetailLighting) {
        return;
    }
    if (wallFlags == 1 && tileX > 0) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX - 1, tileY);
    } else if (wallFlags == 4 && tileX < LightingManager::width - 1) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX + 1, tileY);
    } else if (wallFlags == 8 && tileY > 0) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX, tileY - 1);
    } else if (wallFlags == 2 && tileY < LightingManager::length - 1) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX, tileY + 1);
    } else if (wallFlags == 16 && tileX > 0 && tileY < LightingManager::length - 1) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX - 1, tileY + 1);
    } else if (wallFlags == 32 && tileX < LightingManager::width - 1 && tileY < LightingManager::length - 1) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX + 1, tileY + 1);
    } else if (wallFlags == 128 && tileX > 0 && tileY > 0) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX - 1, tileY - 1);
    } else if (wallFlags == 64 && tileX < LightingManager::width - 1 && tileY > 0) {
        LightingManager::updateLightsForTile(cameraX, cameraY, cameraZ, plane, tileX + 1, tileY - 1);
    }
}

// client!jf.a (Lclient!gi;)V
void LightingManager::addLight(jvm::Ref<Light> light) {
    RT4_NOT_PORTED("LightingManager.addLight(Light)");
    /* Java:
    {
        if (lightCount >= 255) {
            System.out.println("Number of lights added exceeds maximum!");
        } else {
            lights[lightCount++] = light;
        }
    }
    */
}

jboolean LightingManager::matchesStaticLightOverride(jint regionId, jint x, jint y, jint plane) {
    for (jvm::JArray<jint> override_ : LightingManager::STATIC_LIGHT_OVERRIDES) {
        if (override_[0] == regionId && override_[1] == x && override_[2] == y && override_[3] == plane) {
            return true;
        }
    }
    return false;
}

// client!jf.a ()V
void LightingManager::resetActiveLights() {
    for (jint i = 0; i < 4; i++) {
        LightingManager::activeLightIndices[i] = -1;
        LightingManager::disableLight(i);
    }
}

// client!jf.a (IIIIIIII)V
void LightingManager::updateLightsForRegion(jint cameraX, jint cameraY, jint cameraZ, jint plane, jint startTileX, jint startTileY, jint endTileX, jint endTileY) {
    if (!Preferences::highDetailLighting || (LightingManager::cachedPlane == plane && LightingManager::cachedStartTileX == startTileX && LightingManager::cachedStartTileY == startTileY && LightingManager::cachedEndTileX == endTileX && LightingManager::cachedEndTileY == endTileY)) {
        return;
    }
    jint matchCount = 0;
    for (matchCount = 0; matchCount < 4; matchCount++) {
        LightingManager::lightSlotRetained[matchCount] = false;
    }
    matchCount = 0;
    jint candidateCount = 0;
    jint tileX = 0;
    jint tileY = 0;
    for (tileX = startTileX; tileX <= endTileX; tileX++) {
        for (tileY = startTileY; tileY <= endTileY; tileY++) {
            {
                jint packed = LightingManager::lightGrid[plane][tileX][tileY];
                while (true) {
                    while (true) {
                        while (true) {
                            {
                                if (packed == 0) {
                                    goto nextTileY_continue2;
                                }
                                jint lightIdx = (packed & 0xFF) - 1;
                                packed = jvm::iushr(packed, 0x8);
                                jint j = 0;
                                for (j = 0; j < candidateCount; j++) {
                                    if (lightIdx == LightingManager::candidateLightIndices[j]) {
                                        goto checkCandidate_continue3;
                                    }
                                }
                                for (j = 0; j < 4; j++) {
                                    if (lightIdx == LightingManager::activeLightIndices[j]) {
                                        if (!LightingManager::lightSlotRetained[j]) {
                                            LightingManager::lightSlotRetained[j] = true;
                                            matchCount++;
                                            if (matchCount == 4) {
                                                goto scanTiles_break1;
                                            }
                                        }
                                        goto checkCandidate_continue3;
                                    }
                                }
                                LightingManager::candidateLightIndices[candidateCount++] = lightIdx;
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
            if (!LightingManager::lightSlotRetained[tileY]) {
                LightingManager::activeLightIndices[tileY] = LightingManager::candidateLightIndices[tileX];
                LightingManager::lightSlotRetained[tileY] = true;
                LightingManager::enableGlLight(tileY, LightingManager::lights[LightingManager::candidateLightIndices[tileX]], cameraX, cameraY, cameraZ);
                break;
            }
        }
    }
    for (tileX = 0; tileX < 4; tileX++) {
        if (!LightingManager::lightSlotRetained[tileX]) {
            LightingManager::activeLightIndices[tileX] = -1;
            LightingManager::disableLight(tileX);
        }
    }
    LightingManager::cachedPlane = plane;
    LightingManager::cachedStartTileX = startTileX;
    LightingManager::cachedStartTileY = startTileY;
    LightingManager::cachedEndTileX = endTileX;
    LightingManager::cachedEndTileY = endTileY;
}

// client!jf.a (III)V
void LightingManager::initLightGrid() {
    LightingManager::planeCount = 4;
    LightingManager::width = 104;
    LightingManager::length = 104;
    LightingManager::lightGrid = jvm::newArray3D<jint>(LightingManager::planeCount, LightingManager::width, LightingManager::length);
}

// client!jf.a (IIIIII)V
void LightingManager::updateLightsForTile(jint cameraX, jint cameraY, jint cameraZ, jint plane, jint tileX, jint tileY) {
    if (!Preferences::highDetailLighting || (LightingManager::cachedPlane == plane && LightingManager::cachedStartTileX == tileX && LightingManager::cachedStartTileY == tileY && LightingManager::cachedEndTileX == tileX && LightingManager::cachedEndTileY == tileY)) {
        return;
    }
    jint candidateCount = 0;
    for (candidateCount = 0; candidateCount < 4; candidateCount++) {
        LightingManager::lightSlotRetained[candidateCount] = false;
    }
    candidateCount = 0;
    jint packed = LightingManager::lightGrid[plane][tileX][tileY];
    while (true) {
        jint lightIdx = 0;
        jint slot = 0;
        while (packed != 0) {
            {
                lightIdx = (packed & 0xFF) - 1;
                packed = jvm::iushr(packed, 0x8);
                for (slot = 0; slot < 4; slot++) {
                    if (lightIdx == LightingManager::activeLightIndices[slot]) {
                        LightingManager::lightSlotRetained[slot] = true;
                        goto checkLight_continue1;
                    }
                }
                LightingManager::candidateLightIndices[candidateCount++] = lightIdx;
            }
            checkLight_continue1:;
        }
        for (lightIdx = 0; lightIdx < candidateCount; lightIdx++) {
            for (slot = 0; slot < 4; slot++) {
                if (!LightingManager::lightSlotRetained[slot]) {
                    LightingManager::activeLightIndices[slot] = LightingManager::candidateLightIndices[lightIdx];
                    LightingManager::lightSlotRetained[slot] = true;
                    LightingManager::enableGlLight(slot, LightingManager::lights[LightingManager::candidateLightIndices[lightIdx]], cameraX, cameraY, cameraZ);
                    break;
                }
            }
        }
        for (lightIdx = 0; lightIdx < 4; lightIdx++) {
            if (!LightingManager::lightSlotRetained[lightIdx]) {
                LightingManager::activeLightIndices[lightIdx] = -1;
                LightingManager::disableLight(lightIdx);
            }
        }
        LightingManager::cachedPlane = plane;
        LightingManager::cachedStartTileX = tileX;
        LightingManager::cachedStartTileY = tileY;
        LightingManager::cachedEndTileX = tileX;
        LightingManager::cachedEndTileY = tileY;
        return;
    }
}

// client!jf.a (IZ)V
void LightingManager::updateAllLightAnimations(jint cycle, jboolean reset) {
    for (jint i = 0; i < LightingManager::lightCount; i++) {
        LightingManager::lights[i]->updateAnimation(reset, cycle);
    }
    LightingManager::cachedPlane = -1;
    LightingManager::cachedStartTileX = -1;
    LightingManager::cachedStartTileY = -1;
    LightingManager::cachedEndTileX = -1;
    LightingManager::cachedEndTileY = -1;
}

// client!jf.b ()V
void LightingManager::buildLightGrid() {
    for (jint i = 0; i < LightingManager::lightCount; i++) {
        jvm::Ref<Light> light = LightingManager::lights[i];
        jint startLevel = light->level;
        if (light->extendsDown) {
            startLevel = 0;
        }
        jint endLevel = light->level;
        if (light->extendsUp) {
            endLevel = 3;
        }
        for (jint level = startLevel; level <= endLevel; level++) {
            jint profileOffset = 0;
            jint startRow = (light->y >> 7) - light->radius;
            if (startRow < 0) {
                profileOffset = -startRow;
                startRow = 0;
            }
            jint endRow = (light->y >> 7) + light->radius;
            if (endRow > LightingManager::length - 1) {
                endRow = LightingManager::length - 1;
            }
            for (jint row = startRow; row <= endRow; row++) {
                jshort span = light->spanProfile[profileOffset++];
                jint startCol = (light->x >> 7) + (span >> 8) - light->radius;
                jint endCol = startCol + (span & 0xFF) - 1;
                if (startCol < 0) {
                    startCol = 0;
                }
                if (endCol > LightingManager::width - 1) {
                    endCol = LightingManager::width - 1;
                }
                for (jint col = startCol; col <= endCol; col++) {
                    jint packed = LightingManager::lightGrid[level][col][row];
                    if ((packed & 0xFF) == 0) {
                        LightingManager::lightGrid[level][col][row] = packed | (i + 1);
                    } else if ((packed & 0xFF00) == 0) {
                        LightingManager::lightGrid[level][col][row] = packed | ((i + 1) << 8);
                    } else if ((packed & 0xFF0000) == 0) {
                        LightingManager::lightGrid[level][col][row] = packed | ((i + 1) << 16);
                    } else if ((packed & -16777216) == 0) {
                        LightingManager::lightGrid[level][col][row] = packed | ((i + 1) << 24);
                    }
                }
            }
        }
    }
}

// client!jf.a (I)V
void LightingManager::disableLight(jint i) {
    RT4_NOT_PORTED("LightingManager.disableLight(int)");
    /* Java:
    {
        if (enabledLights[i]) {
            enabledLights[i] = false;
            int light = i + 16384 + 4;
            GL2 gl = GlRenderer.gl;
            gl.glDisable(light);
        }
    }
    */
}

// client!jf.a (IIIII)V
void LightingManager::pruneInactiveLights(jint plane, jint tileX1, jint tileY1, jint tileX2, jint tileY2) {
    if (!Preferences::highDetailLighting) {
        return;
    }
    for (jint slot = 0; slot < 4; slot++) {
        {
            if (LightingManager::activeLightIndices[slot] != -1) {
                jint packed = LightingManager::lightGrid[plane][tileX1][tileY1];
                jint lightIdx = 0;
                while (packed != 0) {
                    lightIdx = (packed & 0xFF) - 1;
                    packed = jvm::iushr(packed, 0x8);
                    if (lightIdx == LightingManager::activeLightIndices[slot]) {
                        goto nextSlot_continue1;
                    }
                }
                packed = LightingManager::lightGrid[plane][tileX2][tileY2];
                while (packed != 0) {
                    lightIdx = (packed & 0xFF) - 1;
                    packed = jvm::iushr(packed, 0x8);
                    if (lightIdx == LightingManager::activeLightIndices[slot]) {
                        goto nextSlot_continue1;
                    }
                }
            }
            LightingManager::activeLightIndices[slot] = -1;
            LightingManager::disableLight(slot);
        }
        nextSlot_continue1:;
    }
}

// client!jf.c ()V
void LightingManager::destroy() {
    LightingManager::lights = nullptr;
    LightingManager::activeLightIndices = nullptr;
    LightingManager::enabledLights = nullptr;
    LightingManager::candidateLightIndices = nullptr;
    LightingManager::lightSlotRetained = nullptr;
    LightingManager::lightGrid = nullptr;
}

// client!jf.e ()V
void LightingManager::initGlLightParameters() {
    RT4_NOT_PORTED("LightingManager.initGlLightParameters()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        int i;
        for (i = 0; i < 4; i++) {
            int glLightId = i + 16388;
            gl.glLightfv(glLightId, GL2.GL_AMBIENT, new float[]{0.0F, 0.0F, 0.0F, 1.0F}, 0);
            gl.glLightf(glLightId, GL2.GL_LINEAR_ATTENUATION, 0.0F);
            gl.glLightf(glLightId, GL2.GL_CONSTANT_ATTENUATION, 0.0F);
        }
        for (i = 0; i < 4; i++) {
            activeLightIndices[i] = -1;
            disableLight(i);
        }
    }
    */
}

// client!jf.f ()V
void LightingManager::allocateLightArrays() {
    LightingManager::lights = jvm::JArray<jvm::Ref<Light> >(255);
    LightingManager::activeLightIndices = jvm::JArray<jint>(4);
    LightingManager::enabledLights = jvm::JArray<jboolean>(4);
    LightingManager::candidateLightIndices = jvm::JArray<jint>(4);
    LightingManager::lightSlotRetained = jvm::JArray<jboolean>(4);
    LightingManager::lightGrid = jvm::newArray3D<jint>(LightingManager::planeCount, LightingManager::width, LightingManager::length);
}

// client!jf.a (II[[[Lclient!bj;)V
void LightingManager::renderLightMeshes(jint plane, jint cycle, jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles) {
    RT4_NOT_PORTED("LightingManager.renderLightMeshes(int, int, Tile[][][])");
    /* Java:
    {
        if (!Preferences.highDetailLighting) {
            return;
        }
        GL2 gl = GlRenderer.gl;
        MaterialManager.setMaterial(0, 0);
        GlRenderer.setTextureCombineRgbMode(0);
        GlRenderer.resetTextureMatrix();
        GlRenderer.setTextureId(GlRenderer.defaultTextureId);
        gl.glDepthMask(false);
        GlRenderer.setLightingEnabled(false);
        gl.glBlendFunc(GL2.GL_DST_COLOR, GL2.GL_ONE);
        gl.glFogfv(GL2.GL_FOG_COLOR, new float[]{0.0F, 0.0F, 0.0F, 0.0F}, 0);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_CONSTANT);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_OPERAND0_RGB, GL2.GL_SRC_ALPHA);
        nextLight:
        for (int i = 0; i < lightCount; i++) {
            Light light = lights[i];
            int effectiveLevel = light.level;
            if (light.onBridge) {
                effectiveLevel--;
            }
            if (light.mesh != null) {
                int profileOffset = 0;
                int startRow = (light.y >> 7) - light.radius;
                int endRow = (light.y >> 7) + light.radius;
                if (endRow >= visibleMaxY) {
                    endRow = visibleMaxY - 1;
                }
                if (startRow < visibleMinY) {
                    profileOffset = visibleMinY - startRow;
                    startRow = visibleMinY;
                }
                for (int row = startRow; row <= endRow; row++) {
                    short span = light.spanProfile[profileOffset++];
                    int startCol = (light.x >> 7) + (span >> 8) - light.radius;
                    int endCol = startCol + (span & 0xFF) - 1;
                    if (startCol < visibleMinX) {
                        startCol = visibleMinX;
                    }
                    if (endCol >= visibleMaxX) {
                        endCol = visibleMaxX - 1;
                    }
                    for (int col = startCol; col <= endCol; col++) {
                        Tile tile = null;
                        if (effectiveLevel >= 0) {
                            tile = tiles[effectiveLevel][col][row];
                        }
                        if (effectiveLevel < 0 || tile != null && tile.visible) {
                            GlRenderer.setDepthLayer(201.5F - (float) light.level * 50.0F - 1.5F);
                            gl.glTexEnvfv(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_COLOR, new float[]{0.0F, 0.0F, 0.0F, light.alpha}, 0);
                            light.mesh.draw();
                            continue nextLight;
                        }
                    }
                }
            }
        }
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_TEXTURE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_OPERAND0_RGB, GL2.GL_SRC_COLOR);
        gl.glBlendFunc(GL2.GL_SRC_ALPHA, GL2.GL_ONE_MINUS_SRC_ALPHA);
        gl.glDepthMask(true);
        gl.glFogfv(GL2.GL_FOG_COLOR, FogManager.fogColor, 0);
        gl.glEnableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
        GlRenderer.restoreLighting();
    }
    */
}

// client!jf.a (ILclient!gi;III)V
void LightingManager::enableGlLight(jint slot, jvm::Ref<Light> light, jint cameraX, jint cameraY, jint cameraZ) {
    RT4_NOT_PORTED("LightingManager.enableGlLight(int, Light, int, int, int)");
    /* Java:
    {
        int glLightId = slot + 16384 + 4;
        GL2 gl = GlRenderer.gl;
        if (!enabledLights[slot]) {
            gl.glEnable(glLightId);
            enabledLights[slot] = true;
        }
        gl.glLightf(glLightId, GL2.GL_QUADRATIC_ATTENUATION, light.quadraticAttenuation);
        gl.glLightfv(glLightId, GL2.GL_DIFFUSE, light.diffuse, 0);
        lightPositionTemp[0] = light.x - cameraX;
        lightPositionTemp[1] = light.z - cameraY;
        lightPositionTemp[2] = light.y - cameraZ;
        gl.glLightfv(glLightId, GL2.GL_POSITION, lightPositionTemp, 0);
    }
    */
}

// client!jf.g ()V
void LightingManager::clearLightGrid() {
    LightingManager::lightCount = 0;
    for (jint level = 0; level < LightingManager::planeCount; level++) {
        for (jint x = 0; x < LightingManager::width; x++) {
            for (jint y = 0; y < LightingManager::length; y++) {
                LightingManager::lightGrid[level][x][y] = 0;
            }
        }
    }
}

// static initializers, in Java's textual order
void LightingManager::clinit() {
    lightPositionTemp = jvm::JArray<jfloat>{0.0f, 0.0f, 0.0f, 1.0f};
    STATIC_LIGHT_OVERRIDES = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{8005, 3063, 3046, 2}};
}


} // namespace rt4
