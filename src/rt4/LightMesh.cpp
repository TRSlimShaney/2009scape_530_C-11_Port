// rt4/LightMesh.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LightMesh.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlVertexBufferObject.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/Light.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LightMesh -------------------------------------------------------------

LightMesh::LightMesh() {
}

LightMesh::~LightMesh() {
}

// client!fj.a (Lclient!gi;IIIFFF)I
jint LightMesh::addVertex(jvm::Ref<Light> light, jint x, jint y, jint z, jfloat normalX, jfloat normalY, jfloat normalZ) {
    jlong key = INT64_C(0);
    if (((x & 0x7F) == 0) || ((z & 0x7F) == 0)) {
        key = (jlong)(x + (z << 16));
        jvm::Ref<IntNode> cached = jvm::jcast<IntNode>(this->vertexCache->get(key));
        if (cached != nullptr) {
            return cached->value;
        }
    }
    jint color = light->color;
    jfloat dx = (jfloat)(light->x - x);
    jfloat dy = (jfloat)(light->y - y);
    jfloat dz = (jfloat)(light->z - z);
    jfloat dist = (jfloat)std::sqrt((jdouble)(dx * dx + dy * dy + dz * dz));
    jfloat invDist = 1.0f / dist;
    jfloat dirX = dx * invDist;
    jfloat dirY = dy * invDist;
    jfloat dirZ = dz * invDist;
    jfloat attenuation = dist / (jfloat)((light->radius << 7) + 64);
    jfloat falloff = 1.0f - attenuation * attenuation;
    if (falloff < 0.0f) {
        falloff = 0.0f;
    }
    jfloat dot = dirX * normalX + dirY * normalY + dirZ * normalZ;
    if (dot < 0.0f) {
        dot = 0.0f;
    }
    jfloat intensity = dot * falloff * 2.0f;
    if (intensity > 1.0f) {
        intensity = 1.0f;
    }
    jint r = jvm::f2i((intensity * (jfloat)((color >> 16) & 0xFF)));
    if (r > 255) {
        r = 255;
    }
    jint g = jvm::f2i((intensity * (jfloat)((color >> 8) & 0xFF)));
    if (g > 255) {
        g = 255;
    }
    jint b = jvm::f2i((intensity * (jfloat)(color & 0xFF)));
    if (b > 255) {
        b = 255;
    }
    this->colorR[this->vertexCount] = (jbyte)r;
    this->colorG[this->vertexCount] = (jbyte)g;
    this->colorB[this->vertexCount] = (jbyte)b;
    this->vertexX[this->vertexCount] = x;
    this->vertexY[this->vertexCount] = y;
    this->vertexZ[this->vertexCount] = z;
    this->vertexCache->put(jvm::jnew<IntNode>(this->vertexCount), key);
    return this->vertexCount++;
}

// client!fj.a ()V
void LightMesh::upload() {
    jvm::Ref<Buffer> idxBuf = jvm::jnew<Buffer>(this->indexCount * 4);
    jvm::Ref<Buffer> vtxBuf = jvm::jnew<Buffer>(this->vertexCount * 16);
    jint i = 0;
    if (GlRenderer::bigEndian) {
        for (i = 0; i < this->vertexCount; i++) {
            vtxBuf->p1((jint)this->colorR[i]);
            vtxBuf->p1((jint)this->colorG[i]);
            vtxBuf->p1((jint)this->colorB[i]);
            vtxBuf->p1(255);
            vtxBuf->pFloat((jfloat)this->vertexX[i]);
            vtxBuf->pFloat((jfloat)this->vertexY[i]);
            vtxBuf->pFloat((jfloat)this->vertexZ[i]);
        }
        for (i = 0; i < this->indexCount; i++) {
            idxBuf->p4(this->indices[i]);
        }
    } else {
        for (i = 0; i < this->vertexCount; i++) {
            vtxBuf->p1((jint)this->colorR[i]);
            vtxBuf->p1((jint)this->colorG[i]);
            vtxBuf->p1((jint)this->colorB[i]);
            vtxBuf->p1(255);
            vtxBuf->gFloat((jfloat)this->vertexX[i]);
            vtxBuf->gFloat((jfloat)this->vertexY[i]);
            vtxBuf->gFloat((jfloat)this->vertexZ[i]);
        }
        for (i = 0; i < this->indexCount; i++) {
            idxBuf->ip4(this->indices[i]);
        }
    }
    if (GlRenderer::arbVboSupported) {
        this->vertexVbo = jvm::jnew<GlVertexBufferObject>();
        jvm::Ref<jext::java_nio_ByteBuffer> vtxData = jext::java_nio_ByteBuffer::wrap(vtxBuf->data);
        this->vertexVbo->setArrayBuffer(vtxData);
        this->indexVbo = jvm::jnew<GlVertexBufferObject>();
        jvm::Ref<jext::java_nio_ByteBuffer> idxData = jext::java_nio_ByteBuffer::wrap(idxBuf->data);
        this->indexVbo->setElementArrayBuffer(idxData);
    } else {
        this->vertexBuffer = jext::java_nio_ByteBuffer::allocateDirect(vtxBuf->offset);
        this->vertexBuffer->put(vtxBuf->data);
        this->vertexBuffer->flip();
        this->indexBuffer = jext::java_nio_ByteBuffer::allocateDirect(idxBuf->offset);
        this->indexBuffer->put(idxBuf->data);
        this->indexBuffer->flip();
    }
    this->vertexX = nullptr;
    this->vertexY = nullptr;
    this->vertexZ = nullptr;
    this->colorR = nullptr;
    this->colorG = nullptr;
    this->colorB = nullptr;
    this->indices = nullptr;
    this->vertexCache = nullptr;
}

// client!fj.b ()V
void LightMesh::allocate() {
    this->indices = jvm::JArray<jint>(this->indexCapacity);
    this->vertexX = jvm::JArray<jint>(this->vertexCapacity);
    this->vertexY = jvm::JArray<jint>(this->vertexCapacity);
    this->vertexZ = jvm::JArray<jint>(this->vertexCapacity);
    this->colorR = jvm::JArray<jbyte>(this->vertexCapacity);
    this->colorG = jvm::JArray<jbyte>(this->vertexCapacity);
    this->colorB = jvm::JArray<jbyte>(this->vertexCapacity);
    this->vertexCache = jvm::jnew<HashTable>(IntUtils::clp2(this->vertexCapacity));
}

// client!fj.c ()V
void LightMesh::draw() {
    RT4_NOT_PORTED("LightMesh.draw()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        if (GlRenderer.arbVboSupported) {
            this.vertexVbo.bindArray();
            gl.glInterleavedArrays(GL2.GL_C4UB_V3F, 16, 0L);
            GlRenderer.normalArrayEnabled = false;
            this.indexVbo.bindElementArray();
            gl.glDrawElements(GL2.GL_TRIANGLES, this.indexCount, GL2.GL_UNSIGNED_INT, 0L);
            return;
        }
        if (GlRenderer.arbVboSupported) {
            gl.glBindBuffer(GL2.GL_ARRAY_BUFFER, 0);
            gl.glBindBuffer(GL2.GL_ELEMENT_ARRAY_BUFFER, 0);
        }
        gl.glInterleavedArrays(GL2.GL_C4UB_V3F, 16, this.vertexBuffer);
        GlRenderer.normalArrayEnabled = false;
        gl.glDrawElements(GL2.GL_TRIANGLES, this.indexCount, GL2.GL_UNSIGNED_INT, this.indexBuffer);
    }
    */
}

// client!fj.a ([I)V
void LightMesh::addFan(jvm::JArray<jint> fan) {
    for (jint i = 1; i < fan.length() - 1; i++) {
        this->indices[this->indexCount++] = fan[0];
        this->indices[this->indexCount++] = fan[i];
        this->indices[this->indexCount++] = fan[i + 1];
    }
}


} // namespace rt4
