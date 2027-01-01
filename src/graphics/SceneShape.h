// Not in the original: the triangles of an SD model as a console's vector unit takes them (ps2/SceneFile.h), in groups that
// have the same texture.
#ifndef RT4_SCENESHAPE_H
#define RT4_SCENESHAPE_H

#include <cstdint>
#include <vector>

#include "ps2/SceneFile.h"

namespace rt4 {

class Client;
class SoftwareModel;
struct Texels;

class SceneShape {
public:
    class Places {  // of the textures, in whatever takes them
    public:
        virtual ~Places() {}
        virtual int textureOf(int id, const Texels& texels, bool isOpaque) = 0;
    };
    SceneShape(Client& client, const SoftwareModel& model, Places& places);

    std::vector<int16_t> vertices;  // three of each
    std::vector<scene::Face> faces;
    std::vector<uint16_t> triangles;  // the number in the model of each face
    std::vector<scene::FaceUv> uvs;
    std::vector<scene::Group> groups;
    int16_t lowest[3], highest[3];
    bool isComplete = true;  // or a texture isn't ready, and has its average color
};

} // namespace rt4

#endif
