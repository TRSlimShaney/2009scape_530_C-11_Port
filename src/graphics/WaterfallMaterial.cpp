#include <memory>

#include "core/Arithmetic.h"
#include "client/Client.h"
#include "graphics/GlRenderer.h"
#include "graphics/Material.h"

namespace rt4 {

namespace {

// Streaks that fall down over the texture. The argument: 0x3 how fast they fall, 0x18 how fast they
// change, 0x40 smaller ones, 0x80 along the other side.
class WaterfallMaterial : public Material {
public:
    explicit WaterfallMaterial(Client& client) : Material(client), lists_([this] { beginList(client_); }, [this] { endList(client_); }) {}

    void begin() override { lists_.begin(); }
    void end() override { lists_.end(); }

    void setArgument(int argument) override {
        const float time = (float)client_.gl.animationClock;
        const float change = (float)(((argument >> 3) & 0x3) + 1) * 0.01f;
        const float fall = -0.01f * (float)((argument & 0x3) + 1);
        const float scale = (argument & 0x40) == 0 ? 4.8828125E-4f : 9.765625E-4f;
        const bool alongX = (argument & 0x80) != 0;
        glActiveTexture(GL_TEXTURE1);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        client_.materialState.applyCamera();
        texGenPlane(GL_S, GL_EYE_PLANE, alongX ? scale : 0.0f, 0.0f, alongX ? 0.0f : scale, 0.0f);
        texGenPlane(GL_T, GL_EYE_PLANE, 0.0f, scale, 0.0f, fall * time);
        glPopMatrix();
        if (client_.materialState.hasNoiseDepth) texGenPlane(GL_R, GL_OBJECT_PLANE, 0.0f, 0.0f, 0.0f, time * change);
        else glBindTexture(GL_TEXTURE_2D, client_.materialState.streaks.pictures[truncToInt(time * change * 64.0f) % 64]);
        glActiveTexture(GL_TEXTURE0);
    }

private:
    static void beginList(Client& client) {
        glActiveTexture(GL_TEXTURE1);
        if (client.materialState.hasNoiseDepth) {
            glBindTexture(GL_TEXTURE_3D, client.materialState.streaks.volume);
            texGenMode(GL_R, GL_OBJECT_LINEAR);
            glEnable(GL_TEXTURE_GEN_R);
            glEnable(GL_TEXTURE_3D);
        } else {
            glEnable(GL_TEXTURE_2D);
        }
        texGenMode(GL_S, GL_EYE_LINEAR);
        texGenMode(GL_T, GL_EYE_LINEAR);
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glActiveTexture(GL_TEXTURE0);
    }

    static void endList(Client& client) {
        glActiveTexture(GL_TEXTURE1);
        if (client.materialState.hasNoiseDepth) {
            glDisable(GL_TEXTURE_3D);
            glDisable(GL_TEXTURE_GEN_R);
        } else {
            glDisable(GL_TEXTURE_2D);
        }
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glActiveTexture(GL_TEXTURE0);
    }

    const MaterialLists lists_;
};

} // namespace

std::unique_ptr<Material> makeWaterfallMaterial(Client& client) { return std::unique_ptr<Material>(new WaterfallMaterial(client)); }

} // namespace rt4
