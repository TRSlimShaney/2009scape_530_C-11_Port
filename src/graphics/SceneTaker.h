// Not in the original: takes SD's scene while the client draws it, for a console whose own chips draw it (ps2/client/Live). Rasteriser
// hands over whole models, and the triangles between them, in the order that they are drawn, from back to front.
#ifndef RT4_SCENETAKER_H
#define RT4_SCENETAKER_H

#include "graphics/ModelView.h"
#include "graphics/Texels.h"
#include "graphics/TriangleList.h"

namespace rt4 {

class SoftwareModel;

class SceneTaker {
public:
    virtual ~SceneTaker() {}
    virtual void begin() = 0;
    // A model may be in memory that the next one uses again: nothing of it can be kept without a copy, but for what it
    // doesn't change (SoftwareModel::Identity).
    virtual void addModel(SoftwareModel& model, const ModelView& view, float bias) = 0;
    virtual void addPlain(bool isFlat, int alpha, const Rasteriser::Point& a, const Rasteriser::Point& b, const Rasteriser::Point& c, int rgb, float bias, bool isGround) = 0;
    virtual void addTextured(const TriangleList::Triangle& triangle, int texture, const Texels& texels, float bias) = 0;
    // A triangle of the ground, of which most corners are also those of others
    struct GroundCorner {
        float x, y, near;  // on the picture, and how near it counts as
        float byDistance;  // 1 / z
        float u, v;        // the place in the texture, from 0 to 1
        int color;         // 0xRRGGBB
    };
    virtual void addGround(const GroundCorner (&corners)[3], int texture, float bias) = 0;  // texture: one that isReady, or -1
    virtual bool isReady(int texture) = 0;
    virtual void end() = 0;
    virtual void forget() = 0;  // gives back what it kept of the models, for another map needs the room. Not between begin and end.
};

} // namespace rt4

#endif
