#include <cstdint>
#include <memory>

#include "graphics/GlRenderer.h"
#include "client/Client.h"
#include "graphics/Material.h"
#include "graphics/Materials.h"

namespace rt4 {

namespace {

// What is under water fades into the water's color, the deeper it is. With three texture units light
// moves over it too, on the second one. The argument is the height of the surface, or -1 if the vertices
// have their depths.
class UnderwaterMaterial : public Material {
public:
    UnderwaterMaterial(Client& client)
        : Material(client), light_(client_.materials.depthTextureUnit() == GL_TEXTURE2), depths_(makeDepths()), lists_([this] { beginList(); }, [this] { endList(); }) {}

    void begin() override { lists_.begin(); }
    void end() override { lists_.end(); }

    void setArgument(int surface) override {
        glActiveTexture(GL_TEXTURE1);
        if (light_ || surface >= 0) {
            glPushMatrix();
            glLoadIdentity();
            client_.materialState.applyCamera();
            if (light_) {
                texGenPlane(GL_S, GL_EYE_PLANE, 0.001f, 9.0E-4f, 0.0f, 0.0f);
                texGenPlane(GL_T, GL_EYE_PLANE, 0.0f, 9.0E-4f, 0.001f, 0.0f);
                texGenPlane(GL_R, GL_EYE_PLANE, 0.0f, 0.0f, 0.0f, (float)client_.gl.animationClock * 0.005f);
                glActiveTexture(GL_TEXTURE2);
            }
            float water[4];
            client_.materials.getWaterFogColor(water);
            glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, water);
            if (surface >= 0) {
                const float depth = (float)client_.materialState.waterDepth;
                texGenPlane(GL_S, GL_EYE_PLANE, 0.0f, 1.0f / depth, 0.0f, (float)surface * 1.0f / depth);
                glEnable(GL_TEXTURE_GEN_S);
            } else {
                glDisable(GL_TEXTURE_GEN_S);
            }
            glPopMatrix();
        } else {
            glDisable(GL_TEXTURE_GEN_S);
        }
        glActiveTexture(GL_TEXTURE0);
    }

private:
    static GLuint makeDepths() {
        uint8_t alpha[8];
        for (int i = 0; i < 8; i++) alpha[i] = (uint8_t)((i + 1) * 159 / 8 + 96);
        const GLuint texture = platform::OpenGl::newTexture();
        glBindTexture(GL_TEXTURE_1D, texture);
        glTexImage1D(GL_TEXTURE_1D, 0, GL_ALPHA, 8, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        return texture;
    }

    void beginList() const {
        glActiveTexture(GL_TEXTURE1);
        if (light_) {
            glBindTexture(GL_TEXTURE_3D, client_.materialState.ridges.volume);
            texEnv(GL_COMBINE_RGB, GL_ADD);
            texEnv(GL_OPERAND0_RGB, GL_SRC_COLOR);
            texEnv(GL_COMBINE_ALPHA, GL_REPLACE);
            texEnv(GL_SOURCE0_ALPHA, GL_PREVIOUS);
            for (GLenum coordinate : {GL_S, GL_R, GL_T}) texGenMode(coordinate, GL_EYE_LINEAR);
            texGenMode(GL_Q, GL_OBJECT_LINEAR);
            texGenPlane(GL_Q, GL_OBJECT_PLANE, 0.0f, 0.0f, 0.0f, 1.0f);
            for (GLenum coordinate : {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R, GL_TEXTURE_GEN_Q}) glEnable(coordinate);
            glEnable(GL_TEXTURE_3D);
            glActiveTexture(GL_TEXTURE2);
            texEnv(GL_TEXTURE_ENV_MODE, GL_COMBINE);
        }
        glBindTexture(GL_TEXTURE_1D, depths_);
        texEnv(GL_COMBINE_RGB, GL_INTERPOLATE);
        texEnv(GL_SOURCE0_RGB, GL_CONSTANT);
        texEnv(GL_SOURCE2_RGB, GL_TEXTURE);
        texEnv(GL_COMBINE_ALPHA, GL_REPLACE);
        texEnv(GL_SOURCE0_ALPHA, GL_PREVIOUS);
        texGenMode(GL_S, GL_EYE_LINEAR);
        glEnable(GL_TEXTURE_1D);
        glEnable(GL_TEXTURE_GEN_S);
        glActiveTexture(GL_TEXTURE0);
    }

    void endList() const {
        glActiveTexture(GL_TEXTURE1);
        if (light_) {
            texEnv(GL_COMBINE_RGB, GL_MODULATE);
            texEnv(GL_OPERAND0_RGB, GL_SRC_COLOR);
            texEnv(GL_COMBINE_ALPHA, GL_MODULATE);
            texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
            for (GLenum coordinate : {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R, GL_TEXTURE_GEN_Q}) glDisable(coordinate);
            glDisable(GL_TEXTURE_3D);
            glActiveTexture(GL_TEXTURE2);
            texEnv(GL_TEXTURE_ENV_MODE, GL_MODULATE);
        }
        const float color[] = {0.0f, 1.0f, 0.0f, 1.0f};
        glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, color);
        texEnv(GL_COMBINE_RGB, GL_MODULATE);
        texEnv(GL_SOURCE0_RGB, GL_TEXTURE);
        texEnv(GL_SOURCE2_RGB, GL_CONSTANT);
        texEnv(GL_COMBINE_ALPHA, GL_MODULATE);
        texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
        glDisable(GL_TEXTURE_1D);
        glDisable(GL_TEXTURE_GEN_S);
        glActiveTexture(GL_TEXTURE0);
    }

    const bool light_;
    const GLuint depths_;
    const MaterialLists lists_;
};

} // namespace

std::unique_ptr<Material> makeUnderwaterMaterial(Client& client) { return std::unique_ptr<Material>(new UnderwaterMaterial(client)); }

} // namespace rt4
