#include <algorithm>
#include <cstdint>
#include <memory>

#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "client/Client.h"
#include "graphics/GlRenderer.h"
#include "graphics/Material.h"
#include "graphics/Materials.h"

namespace rt4 {

namespace {

// The surface of water: moving noise instead of a texture, which fades into the water's color far away.
// The noise stands still if the argument is even.
class WaterMaterial : public Material {
public:
    explicit WaterMaterial(Client& client) : Material(client), distance_(makeDistance()), lists_([this] { beginList(); }, [this] { endList(client_); }) {}

    int replaced() const override { return Materials::TEXTURE | Materials::COLORS | Materials::ALPHA | Materials::MATRIX; }

    void begin() override {
        client_.gl.setColorCombine(GL_ADD);
        client_.gl.setAlphaCombine(GL_ADD);
        client_.gl.resetTextureMatrix();
        lists_.begin();
        const float farthest = (float)client_.preferences.viewDistance() - client_.preferences.viewFade();
        float nearest = 2662.4001f + (client_.materialState.cameraPitch - 128.0f) * 0.5f;
        if (nearest >= farthest) nearest = farthest - 1.0f;
        texGenPlane(GL_S, GL_EYE_PLANE, 0.0f, 0.0f, 1.0f / (nearest - farthest), nearest / (nearest - farthest));
        glPopMatrix();
        glActiveTexture(GL_TEXTURE0);
        const float shine[] = {0.1f, 0.1f, 0.15f, 0.1f};
        glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, shine);
    }

    void end() override { lists_.end(); }

    void setArgument(int argument) override {
        glActiveTexture(GL_TEXTURE1);
        glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, client_.materialState.waterColor);
        glActiveTexture(GL_TEXTURE0);
        const bool moving = (argument & 0x1) == 1;
        const int time = client_.gl.animationClock;
        if (!client_.materialState.hasNoiseDepth) {
            client_.gl.setTextureId(client_.materialState.ridges.pictures[moving ? time * 64 / 100 % 64 : 0]);
        } else if (!moving) {
            texGenPlane(GL_R, GL_OBJECT_PLANE, 0.0f, 0.0f, 0.0f, 0.0f);
        } else if (time_ != time) {
            texGenPlane(GL_R, GL_OBJECT_PLANE, 0.0f, 0.0f, 0.0f, (float)time * 0.005f);
            time_ = time;
        }
    }

private:
    static GLuint makeDistance() {
        const uint8_t alpha[] = {0, 255};
        const GLuint texture = platform::OpenGl::newTexture();
        glBindTexture(GL_TEXTURE_1D, texture);
        glTexImage1D(GL_TEXTURE_1D, 0, GL_ALPHA, 2, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        return texture;
    }

    void beginList() const {
        texEnv(GL_OPERAND0_RGB, GL_SRC_COLOR);
        texEnv(GL_SOURCE1_RGB, GL_CONSTANT);
        glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 2.0f);
        texEnv(GL_SOURCE1_ALPHA, GL_CONSTANT);
        texGenMode(GL_S, GL_OBJECT_LINEAR);
        texGenMode(GL_T, GL_OBJECT_LINEAR);
        texGenPlane(GL_S, GL_OBJECT_PLANE, 9.765625E-4f, 0.0f, 0.0f, 0.0f);
        texGenPlane(GL_T, GL_OBJECT_PLANE, 0.0f, 0.0f, 9.765625E-4f, 0.0f);
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        if (client_.materialState.hasNoiseDepth) {
            glBindTexture(GL_TEXTURE_3D, client_.materialState.ridges.volume);
            texGenMode(GL_R, GL_OBJECT_LINEAR);
            texGenMode(GL_Q, GL_OBJECT_LINEAR);
            texGenPlane(GL_Q, GL_OBJECT_PLANE, 0.0f, 0.0f, 0.0f, 1.0f);
            glEnable(GL_TEXTURE_GEN_R);
            glEnable(GL_TEXTURE_GEN_Q);
            glEnable(GL_TEXTURE_3D);
        }
        glActiveTexture(GL_TEXTURE1);
        glEnable(GL_TEXTURE_1D);
        glBindTexture(GL_TEXTURE_1D, distance_);
        texEnv(GL_COMBINE_RGB, GL_INTERPOLATE);
        texEnv(GL_SOURCE0_RGB, GL_CONSTANT);
        texEnv(GL_SOURCE2_RGB, GL_TEXTURE);
        texEnv(GL_COMBINE_ALPHA, GL_INTERPOLATE);
        texEnv(GL_SOURCE0_ALPHA, GL_CONSTANT);
        texEnv(GL_SOURCE2_ALPHA, GL_TEXTURE);
        glEnable(GL_TEXTURE_GEN_S);
        texGenMode(GL_S, GL_EYE_LINEAR);
        glPushMatrix();  // until begin has set the plane
        glLoadIdentity();
    }

    static void endList(Client& client) {
        glActiveTexture(GL_TEXTURE1);
        glDisable(GL_TEXTURE_1D);
        glDisable(GL_TEXTURE_GEN_S);
        texEnv(GL_COMBINE_RGB, GL_MODULATE);
        texEnv(GL_SOURCE0_RGB, GL_TEXTURE);
        texEnv(GL_SOURCE2_RGB, GL_CONSTANT);
        texEnv(GL_COMBINE_ALPHA, GL_MODULATE);
        texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
        texEnv(GL_SOURCE2_ALPHA, GL_CONSTANT);
        glActiveTexture(GL_TEXTURE0);
        texEnv(GL_OPERAND0_RGB, GL_SRC_COLOR);
        texEnv(GL_SOURCE1_RGB, GL_PREVIOUS);
        glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 1.0f);
        texEnv(GL_SOURCE1_ALPHA, GL_PREVIOUS);
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        if (client.materialState.hasNoiseDepth) {
            glDisable(GL_TEXTURE_GEN_R);
            glDisable(GL_TEXTURE_GEN_Q);
            glDisable(GL_TEXTURE_3D);
        }
    }

    const GLuint distance_;
    const MaterialLists lists_;
    int time_ = -1;  // of the noise's place
};

} // namespace

std::unique_ptr<Material> makeWaterMaterial(Client& client) { return std::unique_ptr<Material>(new WaterMaterial(client)); }

} // namespace rt4
