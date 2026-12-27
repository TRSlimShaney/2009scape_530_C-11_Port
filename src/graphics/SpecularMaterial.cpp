#include <cmath>
#include <cstdint>
#include <memory>

#include "config/Preferences.h"
#include "client/Client.h"
#include "core/Arithmetic.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/Material.h"
#include "graphics/Materials.h"

namespace rt4 {

namespace {

// Things that shine, where their texture's alpha says so. The argument is how: from
// 1, a small bright spot, to 3, a wide one. Without cube maps they only get their color's alpha.
class SpecularMaterial : public Material {
public:
    SpecularMaterial(Client& client)
        : Material(client), cubes_(client_.gl.arbTextureCubeMapSupported), thirdUnit_(client_.gl.maxTextureUnits >= 3),
          made_(cubes_ && makeCubes()), lists_([this] { beginList(); }, [this] { endList(); }) {}

    int replaced() const override { return Materials::ALPHA; }

    void begin() override {
        client_.gl.setAlphaCombine(GL_REPLACE);
        if (client_.preferences.highDetailLighting) lists_.begin();
        else texEnv(GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
    }

    void end() override {
        if (client_.preferences.highDetailLighting) lists_.end();
        else texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
    }

    void setArgument(int shine) override {
        if (!client_.preferences.highDetailLighting || !cubes_) return;
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_CUBE_MAP, textures_[shine - 1]);
        glActiveTexture(GL_TEXTURE0);
    }

private:
    // For each direction from the middle of a cube, the light reflected at that side
    bool makeCubes() {
        static const int SIZE = 64;
        static const double POWERS[] = {96.0, 36.0, 12.0};
        for (GLuint& texture : textures_) {
            texture = platform::OpenGl::newTexture();
            glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            for (GLenum side : {GL_TEXTURE_WRAP_R, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_CUBE_MAP, side, GL_CLAMP_TO_EDGE);
        }
        const int divisor = thirdUnit_ ? 2 : 5;
        uint8_t alpha[3][SIZE * SIZE];
        for (int face = 0; face < 6; face++) {
            for (int y = 0; y < SIZE; y++) {
                for (int x = 0; x < SIZE; x++) {
                    const float u = (float)x * 2.0f / 64.0f - 1.0f, v = (float)y * 2.0f / 64.0f - 1.0f;
                    const float scale = (float)(1.0 / std::sqrt((double)(u * u + v * v + 1.0f)));
                    const float faces[] = {-(u * scale), u * scale, v * scale, -(v * scale), scale, -scale};
                    const float light = faces[face];
                    for (int i = 0; i < 3; i++) {
                        const int value = light > 0.0f ? truncToInt(std::pow((double)light, POWERS[i]) * 255.0) : 0;
                        alpha[i][y * SIZE + x] = (uint8_t)(value / divisor);
                    }
                }
            }
            for (int i = 0; i < 3; i++) {
                glBindTexture(GL_TEXTURE_CUBE_MAP, textures_[i]);
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_ALPHA, SIZE, SIZE, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha[i]);
            }
            client_.glCleaner.onCardTexture += (int)sizeof alpha;
        }
        return true;
    }

    void beginList() const {
        if (!cubes_) {
            texEnv(GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
            return;
        }
        glActiveTexture(GL_TEXTURE1);
        for (GLenum coordinate : {GL_S, GL_T, GL_R}) texGenMode(coordinate, GL_NORMAL_MAP);
        for (GLenum coordinate : {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R}) glEnable(coordinate);
        glEnable(GL_TEXTURE_CUBE_MAP);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glRotatef(22.5f, 1.0f, 0.0f, 0.0f);
        glMatrixMode(GL_MODELVIEW);
        if (thirdUnit_) {
            texEnv(GL_COMBINE_RGB, GL_REPLACE);
            texEnv(GL_SOURCE0_RGB, GL_PREVIOUS);
            texEnv(GL_COMBINE_ALPHA, GL_MODULATE);
            glActiveTexture(GL_TEXTURE2);
            texEnv(GL_TEXTURE_ENV_MODE, GL_COMBINE);
            texEnv(GL_COMBINE_RGB, GL_ADD);
            texEnv(GL_SOURCE0_RGB, GL_PREVIOUS);
            texEnv(GL_SOURCE1_RGB, GL_PREVIOUS);
            texEnv(GL_OPERAND1_RGB, GL_SRC_ALPHA);
            glBindTexture(GL_TEXTURE_2D, client_.gl.defaultTextureId);
            glEnable(GL_TEXTURE_2D);
        } else {
            texEnv(GL_COMBINE_RGB, GL_ADD);
            texEnv(GL_OPERAND0_RGB, GL_SRC_ALPHA);
        }
        texEnv(GL_COMBINE_ALPHA, GL_REPLACE);
        texEnv(GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
        glActiveTexture(GL_TEXTURE0);
    }

    void endList() const {
        if (!cubes_) {
            texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
            return;
        }
        glActiveTexture(GL_TEXTURE1);
        for (GLenum coordinate : {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R}) glDisable(coordinate);
        glDisable(GL_TEXTURE_CUBE_MAP);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        texEnv(GL_COMBINE_RGB, GL_MODULATE);
        if (thirdUnit_) {
            texEnv(GL_SOURCE0_RGB, GL_TEXTURE);
            glActiveTexture(GL_TEXTURE2);
            texEnv(GL_TEXTURE_ENV_MODE, GL_MODULATE);
            texEnv(GL_COMBINE_RGB, GL_MODULATE);
            texEnv(GL_SOURCE0_RGB, GL_TEXTURE);
            texEnv(GL_OPERAND1_RGB, GL_SRC_COLOR);
            glDisable(GL_TEXTURE_2D);
        } else {
            texEnv(GL_OPERAND0_RGB, GL_SRC_COLOR);
        }
        texEnv(GL_COMBINE_ALPHA, GL_MODULATE);
        texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
        glActiveTexture(GL_TEXTURE0);
    }

    const bool cubes_, thirdUnit_;
    GLuint textures_[3] = {};
    const bool made_;
    const MaterialLists lists_;
};

} // namespace

std::unique_ptr<Material> makeSpecularMaterial(Client& client) { return std::unique_ptr<Material>(new SpecularMaterial(client)); }

} // namespace rt4
