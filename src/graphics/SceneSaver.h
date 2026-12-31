// Not in the original: writes one frame of SD's scene to a file (ps2/SceneFile.h), for the test program that draws it on a
// PlayStation 2. Rasteriser tells it what is drawn, in the order it is; it has to draw whole models (usesDepth).
#ifndef RT4_SCENESAVER_H
#define RT4_SCENESAVER_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "core/Array.h"
#include "graphics/ChipFiller.h"
#include "graphics/ModelView.h"
#include "graphics/Posing.h"
#include "graphics/Texels.h"
#include "graphics/TriangleList.h"
#include "ps2/SceneFile.h"

namespace rt4 {

class Client;
class SoftwareModel;

class SceneSaver {
public:
    SceneSaver(Client& client, const std::string& path);
    ~SceneSaver();

    void addModel(const Ref<SoftwareModel>& model, const ModelView& view, float bias, bool moves, bool seeThrough);
    void addTriangle(const TriangleList::Triangle& triangle, const std::vector<ChipFiller::Vertex>& outline, const Texels& texels, bool isOpaque);
    // How a model is animated: posing::transform with these, one after the other
    void beginPose(const posing::Body& body, int vertices);
    void addTransform(int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix);
    void endPose(const posing::Body& body, int vertices);
    bool write();
    bool writePicture(const int* pixels, int stride) const;  // beside it, as the client drew it, to compare

private:
    struct Shape {
        std::vector<int16_t> vertices;
        std::vector<scene::Face> faces;
        std::vector<scene::FaceUv> uvs;
        std::vector<scene::Group> groups;
        scene::Shape head;
    };

    struct Pose {
        struct Change {
            scene::Change numbers;
            std::vector<uint8_t> bones;
            std::vector<int32_t> matrix;
        };
        std::vector<int16_t> before, after, sources;
        std::vector<uint16_t> bones;
        std::vector<Change> changes;
    };

    Client& client_;
    const std::string path_;
    std::vector<Pose> poses_;
    std::vector<Texels> textures_;
    std::vector<bool> areOpaque_;
    std::vector<Shape> shapes_;
    std::map<const SoftwareModel*, int> shapeOf_;
    std::vector<Ref<SoftwareModel>> kept_;  // or another one could have the same address
    std::vector<scene::Placement> placements_;
    std::vector<scene::Corner> corners_;
    std::vector<scene::Step> steps_;

    int textureOf(const Texels& texels, bool isOpaque);
    int shapeOf(const Ref<SoftwareModel>& model);
    scene::Step& step(const scene::Step& next);
};

} // namespace rt4

#endif
