// For the files of the materials only; see Materials.h.
#ifndef RT4_MATERIAL_H
#define RT4_MATERIAL_H

#include <memory>
#include <vector>

#include "platform/OpenGL.h"

namespace rt4 {

class Client;

class Material {
protected:
    Client& client_;

public:
    explicit Material(Client& client) : client_(client) {}
    virtual ~Material() {}
    Material(const Material&) = delete;
    Material& operator=(const Material&) = delete;

    virtual void begin() = 0;
    virtual void end() = 0;
    virtual void setArgument(int argument) {}
    virtual int replaced() const { return 0; }
};

std::unique_ptr<Material> makeSpecularMaterial(Client& client);
std::unique_ptr<Material> makeLiquidMaterial(Client& client);
std::unique_ptr<Material> makeUnderwaterMaterial(Client& client);
std::unique_ptr<Material> makeWaterMaterial(Client& client);
std::unique_ptr<Material> makeWaterfallMaterial(Client& client);

// OpenGL's commands for a material's begin and end, recorded once
class MaterialLists {
public:
    template <typename Begin, typename End>
    MaterialLists(const Begin& begin, const End& end) : lists_(glGenLists(2)) {
        glNewList(lists_, GL_COMPILE);
        begin();
        glEndList();
        glNewList(lists_ + 1, GL_COMPILE);
        end();
        glEndList();
    }
    void begin() const { glCallList(lists_); }
    void end() const { glCallList(lists_ + 1); }

private:
    const GLuint lists_;
};

// Noise that moves (NoiseVolumes): one texture with depth, or else one for each picture of it
struct NoiseTexture {
    static const int SIZE = 64;

    int volume = 0;
    std::vector<int> pictures;
};

struct MaterialState {
    bool hasNoiseDepth = false;
    NoiseTexture ridges, streaks;

    float cameraX = 0.0f, cameraY = 0.0f, cameraHeight = 0.0f, cameraPitch = 0.0f, cameraYaw = 0.0f;
    void applyCamera();  // the view from the camera, times OpenGL's matrix

    float waterColor[4] = {0.073f, 0.169f, 0.24f, 1.0f};
    int waterDepth = 128;
};

inline void texEnv(GLenum name, GLint value) { glTexEnvi(GL_TEXTURE_ENV, name, value); }
inline void texGenMode(GLenum coordinate, GLint mode) { glTexGeni(coordinate, GL_TEXTURE_GEN_MODE, mode); }
// coordinate = a x + b y + c z + d
inline void texGenPlane(GLenum coordinate, GLenum plane, float a, float b, float c, float d) {
    const float values[] = {a, b, c, d};
    glTexGenfv(coordinate, plane, values);
}

} // namespace rt4

#endif
