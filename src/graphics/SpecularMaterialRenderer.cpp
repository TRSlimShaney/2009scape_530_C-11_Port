#include "graphics/SpecularMaterialRenderer.h"

#include <cmath>

#include "config/Preferences.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialRenderer.h"
#include "platform/OpenGL.h"

namespace rt4 {

SpecularMaterialRenderer::SpecularMaterialRenderer() {
    if (GlRenderer::arbTextureCubeMapSupported && GlRenderer::maxTextureUnits >= 2) {
        createCubeMapTextures();
        for (int texture : cubeMapTextureIds) {
            glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            for (GLenum side : {GL_TEXTURE_WRAP_R, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_CUBE_MAP, side, GL_CLAMP_TO_EDGE);
        }
        limitedTextureUnits = GlRenderer::maxTextureUnits < 3;
    }
    initDisplayLists();
}

void SpecularMaterialRenderer::initDisplayLists() {
    displayListBase = glGenLists(2);
    glNewList(displayListBase, GL_COMPILE);
    if (cubeMapTextureIds == nullptr) {
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
    } else {
        glActiveTexture(GL_TEXTURE1);
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_NORMAL_MAP);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_NORMAL_MAP);
        glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_NORMAL_MAP);
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glEnable(GL_TEXTURE_GEN_R);
        glEnable(GL_TEXTURE_CUBE_MAP);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glRotatef(22.5f, 1.0f, 0.0f, 0.0f);
        glMatrixMode(GL_MODELVIEW);
        if (limitedTextureUnits) {
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_ALPHA);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
        } else {
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
            glActiveTexture(GL_TEXTURE2);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_ALPHA);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
            glBindTexture(GL_TEXTURE_2D, GlRenderer::defaultTextureId);
            glEnable(GL_TEXTURE_2D);
        }
        glActiveTexture(GL_TEXTURE0);
    }
    glEndList();
    glNewList(displayListBase + 1, GL_COMPILE);
    if (cubeMapTextureIds == nullptr) {
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
    } else {
        glActiveTexture(GL_TEXTURE1);
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glDisable(GL_TEXTURE_GEN_R);
        glDisable(GL_TEXTURE_CUBE_MAP);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        if (limitedTextureUnits) {
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
        } else {
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
            glActiveTexture(GL_TEXTURE2);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
            glDisable(GL_TEXTURE_2D);
        }
        glActiveTexture(GL_TEXTURE0);
    }
    glEndList();
}

void SpecularMaterialRenderer::unbind() {
    if (Preferences::highDetailLighting) {
        glCallList(displayListBase + 1);
    } else {
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
    }
}

int SpecularMaterialRenderer::getFlags() {
    return 4;
}

void SpecularMaterialRenderer::bind() {
    GlRenderer::setTextureCombineAlphaMode(1);
    if (Preferences::highDetailLighting) {
        glCallList(displayListBase);
    } else {
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
    }
}

void SpecularMaterialRenderer::setArgument(int level) {
    if (Preferences::highDetailLighting && cubeMapTextureIds != nullptr) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapTextureIds[level - 1]);
        glActiveTexture(GL_TEXTURE0);
    }
}

// For each direction from the middle of a cube the light reflected at that side, on three materials:
// the sharper the higher the power.
void SpecularMaterialRenderer::createCubeMapTextures() {
    static const int SIZE = 64;
    static const double POWERS[] = {96.0, 36.0, 12.0};
    cubeMapTextureIds = Array<int>(3);
    for (int& texture : cubeMapTextureIds) texture = platform::OpenGl::newTexture();
    const int divisor = GlRenderer::maxTextureUnits < 3 ? 5 : 2;
    uint8_t alpha[3][SIZE * SIZE];
    for (int face = 0; face < 6; face++) {
        for (int row = 0; row < SIZE; row++) {
            for (int column = 0; column < SIZE; column++) {
                const float u = (float)column * 2.0f / 64.0f - 1.0f;
                const float v = (float)row * 2.0f / 64.0f - 1.0f;
                const float scale = (float)(1.0 / std::sqrt((double)(u * u + v * v + 1.0f)));
                const float faces[] = {-(u * scale), u * scale, v * scale, -(v * scale), scale, -scale};
                const float light = faces[face];
                for (int i = 0; i < 3; i++) {
                    const int value = light > 0.0f ? truncToInt(std::pow((double)light, POWERS[i]) * 255.0) : 0;
                    alpha[i][row * SIZE + column] = (uint8_t)(value / divisor);
                }
            }
        }
        for (int i = 0; i < 3; i++) {
            glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapTextureIds[i]);
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_ALPHA, SIZE, SIZE, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha[i]);
        }
        GlCleaner::onCardTexture += (int)sizeof alpha;
    }
}

} // namespace rt4
