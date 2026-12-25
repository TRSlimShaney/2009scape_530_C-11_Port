#include "world/LightMesh.h"

#include <cmath>

#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/Node.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlVertexBufferObject.h"
#include "world/Light.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

LightMesh::LightMesh() = default;
LightMesh::~LightMesh() = default;

int LightMesh::addVertex(Ref<Light> light, int x, int y, int z, float normalX, float normalY, float normalZ) {
    int64_t key = INT64_C(0);
    if (((x & 0x7F) == 0) || ((z & 0x7F) == 0)) {
        key = (int64_t)(x + (z << 16));
        Ref<IntNode> cached = vertexCache->get(key);
        if (cached != nullptr) {
            return cached->value;
        }
    }
    int color = light->color;
    float dx = (float)(light->x - x);
    float dy = (float)(light->y - y);
    float dz = (float)(light->z - z);
    float dist = (float)std::sqrt((double)(dx * dx + dy * dy + dz * dz));
    float invDist = 1.0f / dist;
    float dirX = dx * invDist;
    float dirY = dy * invDist;
    float dirZ = dz * invDist;
    float attenuation = dist / (float)((light->radius << 7) + 64);
    float falloff = 1.0f - attenuation * attenuation;
    if (falloff < 0.0f) {
        falloff = 0.0f;
    }
    float dot = dirX * normalX + dirY * normalY + dirZ * normalZ;
    if (dot < 0.0f) {
        dot = 0.0f;
    }
    float intensity = dot * falloff * 2.0f;
    if (intensity > 1.0f) {
        intensity = 1.0f;
    }
    int r = truncToInt(intensity * (float)((color >> 16) & 0xFF));
    if (r > 255) {
        r = 255;
    }
    int g = truncToInt(intensity * (float)((color >> 8) & 0xFF));
    if (g > 255) {
        g = 255;
    }
    int b = truncToInt(intensity * (float)(color & 0xFF));
    if (b > 255) {
        b = 255;
    }
    colorR[vertexCount] = (int8_t)r;
    colorG[vertexCount] = (int8_t)g;
    colorB[vertexCount] = (int8_t)b;
    vertexX[vertexCount] = x;
    vertexY[vertexCount] = y;
    vertexZ[vertexCount] = z;
    vertexCache->put(makeRef<IntNode>(vertexCount), key);
    return vertexCount++;
}

void LightMesh::upload() {
    Ref<Buffer> idxBuf = makeRef<Buffer>(indexCount * 4);
    Ref<Buffer> vtxBuf = makeRef<Buffer>(vertexCount * 16);
    int i = 0;
    if (GlRenderer::bigEndian) {
        for (i = 0; i < vertexCount; i++) {
            vtxBuf->p1((int)colorR[i]);
            vtxBuf->p1((int)colorG[i]);
            vtxBuf->p1((int)colorB[i]);
            vtxBuf->p1(255);
            vtxBuf->pFloat((float)vertexX[i]);
            vtxBuf->pFloat((float)vertexY[i]);
            vtxBuf->pFloat((float)vertexZ[i]);
        }
        for (i = 0; i < indexCount; i++) {
            idxBuf->p4(indices[i]);
        }
    } else {
        for (i = 0; i < vertexCount; i++) {
            vtxBuf->p1((int)colorR[i]);
            vtxBuf->p1((int)colorG[i]);
            vtxBuf->p1((int)colorB[i]);
            vtxBuf->p1(255);
            vtxBuf->ipFloat((float)vertexX[i]);
            vtxBuf->ipFloat((float)vertexY[i]);
            vtxBuf->ipFloat((float)vertexZ[i]);
        }
        for (i = 0; i < indexCount; i++) {
            idxBuf->ip4(indices[i]);
        }
    }
    if (GlRenderer::arbVboSupported) {
        vertexVbo = makeRef<GlVertexBufferObject>();
        Ref<jext::java_nio_ByteBuffer> vtxData = jext::java_nio_ByteBuffer::wrap(vtxBuf->data);
        vertexVbo->setArrayBuffer(vtxData);
        indexVbo = makeRef<GlVertexBufferObject>();
        Ref<jext::java_nio_ByteBuffer> idxData = jext::java_nio_ByteBuffer::wrap(idxBuf->data);
        indexVbo->setElementArrayBuffer(idxData);
    } else {
        vertexBuffer = jext::java_nio_ByteBuffer::allocateDirect(vtxBuf->offset);
        vertexBuffer->put(vtxBuf->data);
        vertexBuffer->flip();
        indexBuffer = jext::java_nio_ByteBuffer::allocateDirect(idxBuf->offset);
        indexBuffer->put(idxBuf->data);
        indexBuffer->flip();
    }
    vertexX = nullptr;
    vertexY = nullptr;
    vertexZ = nullptr;
    colorR = nullptr;
    colorG = nullptr;
    colorB = nullptr;
    indices = nullptr;
    vertexCache = nullptr;
}

void LightMesh::allocate() {
    indices = Array<int>(indexCapacity);
    vertexX = Array<int>(vertexCapacity);
    vertexY = Array<int>(vertexCapacity);
    vertexZ = Array<int>(vertexCapacity);
    colorR = Array<int8_t>(vertexCapacity);
    colorG = Array<int8_t>(vertexCapacity);
    colorB = Array<int8_t>(vertexCapacity);
    vertexCache = makeRef<HashTable<IntNode>>(ints::roundUpToPowerOf2(vertexCapacity));
}

void LightMesh::draw() {
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (GlRenderer::arbVboSupported) {
        vertexVbo->bindArray();
        gl->glInterleavedArrays(10787, 16, INT64_C(0));
        GlRenderer::normalArrayEnabled = false;
        indexVbo->bindElementArray();
        gl->glDrawElements(4, indexCount, 5125, INT64_C(0));
        return;
    }
    if (GlRenderer::arbVboSupported) {
        gl->glBindBuffer(34962, 0);
        gl->glBindBuffer(34963, 0);
    }
    gl->glInterleavedArrays(10787, 16, Ref<jext::java_nio_Buffer>(vertexBuffer));
    GlRenderer::normalArrayEnabled = false;
    gl->glDrawElements(4, indexCount, 5125, Ref<jext::java_nio_Buffer>(indexBuffer));
}

void LightMesh::addFan(Array<int> fan) {
    for (int i = 1; i < fan.length() - 1; i++) {
        indices[indexCount++] = fan[0];
        indices[indexCount++] = fan[i];
        indices[indexCount++] = fan[i + 1];
    }
}

} // namespace rt4
