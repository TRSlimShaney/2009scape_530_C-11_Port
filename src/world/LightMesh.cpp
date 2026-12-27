#include "world/LightMesh.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/Arithmetic.h"
#include "core/Array.h"
#include "graphics/GlBuffer.h"
#include "graphics/GlRenderer.h"
#include "platform/OpenGL.h"
#include "world/Light.h"

namespace rt4 {

namespace {

template <typename T>
Owned<GlBuffer> upload(Client& client, const std::vector<T>& from) {
    Array<int8_t> bytes((int)(from.size() * sizeof(T)));
    std::memcpy(bytes.data(), from.data(), bytes.length());
    Owned<GlBuffer> buffer = makeOwned<GlBuffer>();
    buffer->upload(client, bytes, bytes.length());
    return buffer;
}

} // namespace

LightMesh::LightMesh() = default;
LightMesh::~LightMesh() = default;

int LightMesh::addVertex(const Light& light, int x, int y, int z, float normalX, float normalY, float normalZ) {
    const int index = (int)vertices_.size();
    if ((x & 0x7F) == 0 || (z & 0x7F) == 0) {
        const auto added = shared_.insert(std::make_pair(x + (z << 16), index));
        if (!added.second) return added.first->second;
    }
    const float dx = (float)(light.x - x), dy = (float)(light.y - y), dz = (float)(light.z - z);
    const float distance = (float)std::sqrt((double)(dx * dx + dy * dy + dz * dz));
    const float inverse = 1.0f / distance;
    const float part = distance / (float)((light.radius << 7) + 64);
    const float falloff = std::max(1.0f - part * part, 0.0f);
    const float facing = std::max(dx * inverse * normalX + dy * inverse * normalY + dz * inverse * normalZ, 0.0f);
    const float intensity = std::min(facing * falloff * 2.0f, 1.0f);
    const auto channel = [&](int shift) { return (uint8_t)truncToInt(intensity * (float)(light.color >> shift & 0xFF)); };
    vertices_.push_back({{channel(16), channel(8), channel(0), 255}, (float)x, (float)y, (float)z});
    return index;
}

void LightMesh::addFan(const std::vector<int>& polygon) {
    for (size_t i = 2; i < polygon.size(); i++) indices_.insert(indices_.end(), {polygon[0], polygon[i - 1], polygon[i]});
}

void LightMesh::upload(Client& client) {
    vertexBuffer_ = rt4::upload(client, vertices_);
    indexBuffer_ = rt4::upload(client, indices_);
    indexCount_ = (int)indices_.size();
    vertices_ = std::vector<Vertex>();
    indices_ = std::vector<int>();
    shared_ = std::unordered_map<int, int>();
}

void LightMesh::draw(Client& client) {
    vertexBuffer_->bindArray(client);
    glInterleavedArrays(GL_C4UB_V3F, sizeof(Vertex), vertexBuffer_->at(0));
    client.gl.normalArrayChanged(false);
    indexBuffer_->bindElementArray(client);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, indexBuffer_->at(0));
}

} // namespace rt4
