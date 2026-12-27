#include "graphics/GlTile.h"

#include "client/Client.h"
#include <algorithm>
#include <cstddef>
#include <cstring>

#include "config/Preferences.h"
#include "graphics/GlBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "platform/OpenGL.h"
#include "world/SceneRenderer.h"

namespace rt4 {

GlTile::GlTile(int texture, float textureScale, bool blend, bool underwater, int underwaterColor)
    : texture(texture), textureScale(textureScale), blend(blend), underwater(underwater), underwaterColor(underwaterColor) {}

GlTile::~GlTile() = default;

int GlTile::addVertex(int x, int y, int z, float normalX, float normalY, float normalZ, int color, float depth) {
    const int index = (int)vertices_.size();
    if ((x & 0x7F) == 0 || (z & 0x7F) == 0) {
        const int64_t place = (int64_t)(x + (z << 16)) + ((int64_t)color << 32);
        if (place != 0) {
            const auto added = shared_.insert(std::make_pair(place, index));
            if (!added.second) {
                float& height = vertices_[added.first->second].y;
                height = std::min(height, (float)y);
                return added.first->second;
            }
        }
    }
    const Vertex vertex = {(float)x, (float)y, (float)z,
                           {(uint8_t)(color >> 24), (uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color},
                           normalX, normalY, normalZ, (float)x / textureScale, (float)z / textureScale, depth};
    vertices_.push_back(vertex);
    return index;
}

void GlTile::addFace(int level, int tileX, int tileY, ArrayView<const int> polygon, ArrayView<const int> overlay, bool seeThrough) {
    for (int i = 1; i < polygon.length() - 1; i++) triangles_.insert(triangles_.end(), {polygon[0], polygon[i], polygon[i + 1]});
    if (blend && !overlay.empty()) overlays_.insert(overlays_.end(), overlay.begin(), overlay.end());
    faces_.push_back(Face{SceneRenderer::indexOf(level, tileX, tileY), (int)triangles_.size(), (int)overlays_.size(), blend && seeThrough});
}

void GlTile::upload() {
    const int stride = underwater ? sizeof(Vertex) : offsetof(Vertex, depth);
    Array<int8_t> data((int)vertices_.size() * stride);
    int8_t* to = data.data();
    for (const Vertex& vertex : vertices_) {
        std::memcpy(to, &vertex, stride);
        to += stride;
    }
    buffer_ = makeOwned<GlBuffer>();
    buffer_->upload(data, data.length());
    vertices_ = std::vector<Vertex>();
    shared_ = std::unordered_map<int64_t, int>();
}

void GlTile::renderTiles(float depthLayer, bool depthOnly) {
    std::vector<int>& solid = theClient().gl.solidIndices;
    std::vector<int>& seeThrough = theClient().gl.seeThroughIndices;
    solid.clear();
    seeThrough.clear();
    int triangle = 0, overlay = 0;
    for (const Face& face : faces_) {
        if (theClient().sceneRenderer.isUntouched(face.tile)) {
            if (overlay != face.overlayEnd) seeThrough.insert(seeThrough.end(), overlays_.begin() + overlay, overlays_.begin() + face.overlayEnd);
            std::vector<int>& indices = face.seeThrough ? seeThrough : solid;
            for (int i = triangle; i < face.triangleEnd; i++) indices.push_back(triangles_[i]);
        }
        triangle = face.triangleEnd;
        overlay = face.overlayEnd;
    }
    if (solid.empty() && seeThrough.empty()) return;
    if (texture == -1 || depthOnly) {
        theClient().gl.setTextureId(-1);
        theClient().materials.clear();
    } else {
        theClient().rasteriser.textures->bind(texture);
    }
    const int stride = underwater ? sizeof(Vertex) : offsetof(Vertex, depth);
    buffer_->bindArray();
    glVertexPointer(3, GL_FLOAT, stride, buffer_->at(offsetof(Vertex, x)));
    glColorPointer(4, GL_UNSIGNED_BYTE, stride, buffer_->at(offsetof(Vertex, color)));
    if (theClient().preferences.highDetailLighting) glNormalPointer(GL_FLOAT, stride, buffer_->at(offsetof(Vertex, normalX)));
    glTexCoordPointer(2, GL_FLOAT, stride, buffer_->at(offsetof(Vertex, u)));
    if (underwater) {
        glClientActiveTexture(theClient().materials.depthTextureUnit());
        glTexCoordPointer(1, GL_FLOAT, stride, buffer_->at(offsetof(Vertex, depth)));
        glClientActiveTexture(GL_TEXTURE0);
    }
    if (theClient().gl.arbVboSupported) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    if (!solid.empty()) {
        theClient().gl.setDepthLayer(depthLayer);
        glDrawElements(GL_TRIANGLES, (GLsizei)solid.size(), GL_UNSIGNED_INT, solid.data());
    }
    if (!seeThrough.empty()) {
        theClient().gl.setDepthLayer(depthLayer - 100.0f);
        theClient().gl.disableDepthMask();
        glDrawElements(GL_TRIANGLES, (GLsizei)seeThrough.size(), GL_UNSIGNED_INT, seeThrough.data());
        theClient().gl.enableDepthMask();
    }
}

} // namespace rt4
