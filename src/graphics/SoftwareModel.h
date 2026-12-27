#ifndef RT4_SOFTWAREMODEL_H
#define RT4_SOFTWAREMODEL_H

#include <memory>
#include <cstdint>

#include "core/Array.h"
#include "graphics/Model.h"

namespace rt4 {

class Client;
class RawModel;

// A model for the software renderer, which draws its triangles from back to front.
class SoftwareModel : public Model {
public:
    struct CopyTarget;  // what is changed for each frame, and used again

    // How triangles are sorted: by their exact depth, or (the usual way in SD) in the order they have
    // in the model where the depth is the same.

    SoftwareModel() : Model(false) {}
    SoftwareModel(Client& client, RawModel& model, int ambient, int contrast, int lightX, int lightY, int lightZ);
    SoftwareModel(const SoftwareModel& other) = default;  // shares everything

    virtual Ref<Model> copyForLoc(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual Ref<Model> copyForEntity(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual Ref<Model> copyForAnimation(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    Ref<SoftwareModel> joinedWith(const Ref<Model>& other) const;
    // Changed for the slope at x, y, z: a copy, or this one itself if that is allowed or it is flat there.
    Ref<SoftwareModel> onTerrain(int skew, int amount, const HeightMap& heights, const HeightMap* above, int x, int y, int z, bool mayChange);

    virtual void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int plane) override;
    virtual void draw(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int64_t key) override;
    void drawWithoutPerspective(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int zoom);

private:
    enum : int { FLAT = -1, HIDDEN = -2 };  // instead of a colour C

    // The corners of the textures; see TextureMapping, of which this renderer does only the FLAT type.
    struct TexturePlane {
        int p, m, n;
    };

    Array<int> triangleA_, triangleB_, triangleC_;
    // At each corner. With a texture, how light it is; else a colour, and above it (from bit 17) the
    // light that fell on it, to change the colour later.
    Array<int> colorA_, colorB_, colorC_;
    Array<int8_t> priorities_;  // missing: all the same
    int8_t priority_ = 0;
    Array<int8_t> trianglePlanes_;  // -1: the texture's corners are the triangle's
    Array<TexturePlane> planes_;
    bool shadesOutdated_ = false;

    Ref<Model> copyTo(CopyTarget& target, bool shareAlpha, bool shareColors) const;

    virtual void colorsChanged() override { shadesOutdated_ = true; }
    virtual void finishAnimation() override;

    void turnForDrawing(Client& client, int yaw, int roll, int pitch, int x, int y, int z) const;
    void drawTriangles(Client& client, int64_t key, bool picks, int depthOffset, int maxDepth, bool mayBeBehind) const;
    void drawSorted(Client& client) const;
    void drawTriangle(Client& client, int triangle) const;
};

// What the ones that are drawn or made share while that is done
class SoftwareModelWork {
public:
    SoftwareModelWork();
    ~SoftwareModelWork();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;
};

} // namespace rt4

#endif
