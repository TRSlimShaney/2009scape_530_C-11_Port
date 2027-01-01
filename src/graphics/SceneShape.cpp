#include "graphics/SceneShape.h"

#include <algorithm>
#include <cmath>

#include "client/Client.h"
#include "core/ColorUtils.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareModel.h"
#include "graphics/Textures.h"

namespace rt4 {

namespace {

struct Vector {
    float x, y, z;
};
Vector operator-(const Vector& a, const Vector& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float dot(const Vector& a, const Vector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

int16_t toUv(float value) { return (int16_t)std::min(std::max(std::floor(value * scene::FaceUv::ONE + 0.5f), -32768.0f), 32767.0f); }

} // namespace

SceneShape::SceneShape(Client& client, const SoftwareModel& model, Places& places) {
    std::fill(lowest, lowest + 3, INT16_MAX);
    std::fill(highest, highest + 3, INT16_MIN);
    const auto vertex = [&](int i) {
        int place[3];
        model.getVertex(i, place);
        return Vector{(float)place[0], (float)place[1], (float)place[2]};
    };
    for (int i = 0; i < model.vertexCount; i++) {
        int place[3];
        model.getVertex(i, place);
        for (int k = 0; k < 3; k++) {
            vertices.push_back((int16_t)place[k]);
            lowest[k] = std::min(lowest[k], (int16_t)place[k]);
            highest[k] = std::max(highest[k], (int16_t)place[k]);
        }
    }
    struct Drawn {
        bool isSeeThrough;
        int texture, triangle;
        scene::Face face;
        scene::FaceUv uv;
    };
    std::vector<Drawn> all;
    Textures& textures = *client.rasteriser.textures;
    for (int i = 0; i < model.triangleCount; i++) {
        SoftwareModel::ShownTriangle from;
        if (!model.getShown(i, from)) continue;
        Drawn drawn = {from.alpha != 0, -1, i, {}, {}};
        drawn.face.alpha = (uint16_t)from.alpha;
        for (int k = 0; k < 3; k++) {
            drawn.face.corners[k] = (uint16_t)from.corners[k];
            drawn.face.colors[k] = (uint16_t)from.colors[k];
        }
        if (from.texture != -1) {
            const Texels texels = from.alpha <= 10 ? client.rasteriser.texelsOf(from.texture) : Texels();
            if (texels != nullptr) {
                drawn.texture = places.textureOf(from.texture, texels, textures.info(from.texture).opaque);
                // Where the corners are between those of the texture, seen from straight above them. SD looks from the camera
                // instead, which is the same for all that lie in the texture's plane.
                const Vector p = vertex(from.p), right = vertex(from.m) - p, down = vertex(from.n) - p;
                const float rr = dot(right, right), dd = dot(down, down), rd = dot(right, down), whole = rr * dd - rd * rd;
                for (int k = 0; k < 3 && whole != 0; k++) {
                    const Vector corner = vertex(from.corners[k]) - p;
                    const float alongRight = dot(corner, right), alongDown = dot(corner, down);
                    drawn.uv.uv[k][0] = toUv((alongRight * dd - alongDown * rd) / whole);
                    drawn.uv.uv[k][1] = toUv((alongDown * rr - alongRight * rd) / whole);
                }
                for (uint16_t& light : drawn.face.colors) light = std::min(light, (uint16_t)255);
            } else {
                isComplete &= from.alpha > 10;
                for (uint16_t& color : drawn.face.colors) color = (uint16_t)colors::shade(textures.info(from.texture).averageColor, color);
            }
        }
        all.push_back(drawn);
    }
    std::stable_sort(all.begin(), all.end(), [](const Drawn& a, const Drawn& b) { return a.isSeeThrough != b.isSeeThrough ? b.isSeeThrough : a.texture < b.texture; });
    for (const Drawn& each : all) {
        if (groups.empty() || groups.back().texture != each.texture || (groups.back().isSeeThrough != 0) != each.isSeeThrough) {
            groups.push_back({each.texture, (uint32_t)faces.size(), 0, (uint32_t)uvs.size(), each.isSeeThrough});
        }
        groups.back().faces++;
        faces.push_back(each.face);
        triangles.push_back((uint16_t)each.triangle);
        if (each.texture != -1) uvs.push_back(each.uv);
    }
}

} // namespace rt4
