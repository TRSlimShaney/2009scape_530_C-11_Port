// rt4/ShadowModelList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ShadowModelList.h"

#include "rt4/AnimFrameset.h"
#include "rt4/GlBoundingBox.h"
#include "rt4/GlBuffer.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/MathUtils.h"
#include "rt4/Model.h"
#include "rt4/Player.h"
#include "rt4/RawModel.h"
#include "rt4/SceneGraph.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareModel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ShadowModelList -------------------------------------------------------

jvm::Ref<SoftLruHashTable> ShadowModelList::SHADOWS;

ShadowModelList::ShadowModelList() {
}

ShadowModelList::~ShadowModelList() {
}

// client!kh.a (II)V
void ShadowModelList::clean() {
    ShadowModelList::SHADOWS->clean(5);
}

// client!ug.b (B)V
void ShadowModelList::removeSoft() {
    ShadowModelList::SHADOWS->removeSoft();
}

// client!dc.a (IZLclient!tk;IIIIILclient!ak;IIIIB)Lclient!ak;
jvm::Ref<Model> ShadowModelList::getOrCreateShadow(jint innerAlpha, jboolean adjustForAngle, jvm::Ref<SeqType> seq, jint fineX, jint innerColor, jint fineZ, jint outerColor, jint radius, jvm::Ref<Model> model, jint angle, jint frame, jint centerHeight, jint outerAlpha) {
    jlong hashKey = ((jlong)innerColor << 48) + (jlong)(radius + (innerAlpha << 16) + (outerAlpha << 24)) + ((jlong)outerColor << 32);
    jvm::Ref<Model> shadowModel = jvm::jcast<Model>(ShadowModelList::SHADOWS->get(hashKey));
    jint maxZ = 0;
    jint maxX = 0;
    jint minZ = 0;
    jint i = 0;
    jint v = 0;
    if (shadowModel == nullptr) {
        jbyte segmentCount = 0;
        if (radius == 1) {
            segmentCount = (jbyte)9;
        } else if (radius == 2) {
            segmentCount = (jbyte)12;
        } else if (radius == 3) {
            segmentCount = (jbyte)15;
        } else if (radius == 4) {
            segmentCount = (jbyte)18;
        } else {
            segmentCount = (jbyte)21;
        }
        jvm::JArray<jint> ringRadii = jvm::JArray<jint>{64, 96, 128};
        jvm::Ref<RawModel> rawModel = jvm::jnew<RawModel>(segmentCount * 3 + 1, -segmentCount + segmentCount * 3 * 2, 0);
        maxZ = rawModel->addOrReuseGroundVertex(0, 0);
        jvm::JArray<jvm::JArray<jint> > ringVertices = jvm::newArray2D<jint>(3, segmentCount);
        for (maxX = 0; maxX < 3; maxX++) {
            minZ = ringRadii[maxX];
            i = ringRadii[maxX];
            for (jint seg = 0; seg < segmentCount; seg++) {
                jint segAngle = jvm::idiv((seg << 11), segmentCount);
                jint z = (fineZ + MathUtils::cos[segAngle] * i) >> 16;
                v = (fineX + MathUtils::sin[segAngle] * minZ) >> 16;
                ringVertices[maxX][seg] = rawModel->addOrReuseGroundVertex(v, z);
            }
        }
        for (maxX = 0; maxX < 3; maxX++) {
            minZ = (maxX * 256 + 128) / 3;
            i = 256 - minZ;
            jbyte alpha = (jbyte)((outerAlpha * minZ + innerAlpha * i) >> 8);
            jshort color = (jshort)(((((outerColor & 0x7F) * i + (innerColor & 0x7F) * minZ) & 0x7F00) + ((i * (outerColor & 0x380) + minZ * (innerColor & 0x380)) & 0x38000) + ((minZ * (innerColor & 0xFC00) + (outerColor & 0xFC00) * i) & 0xFC0000)) >> 8);
            for (v = 0; v < segmentCount; v++) {
                if (maxX == 0) {
                    rawModel->addTriangle(maxZ, ringVertices[0][jvm::irem((v + 1), segmentCount)], ringVertices[0][v], color, alpha);
                } else {
                    rawModel->addTriangle(ringVertices[maxX - 1][v], ringVertices[maxX - 1][jvm::irem((v + 1), segmentCount)], ringVertices[maxX][jvm::irem((v + 1), segmentCount)], color, alpha);
                    rawModel->addTriangle(ringVertices[maxX - 1][v], ringVertices[maxX][jvm::irem((v + 1), segmentCount)], ringVertices[maxX][v], color, alpha);
                }
            }
        }
        shadowModel = rawModel->createModel(64, 768, -50, -10, -50);
        ShadowModelList::SHADOWS->put(shadowModel, hashKey);
    }
    jint halfExtent = radius * 64 - 1;
    jint minX = -halfExtent;
    jint boundsMinZ = -halfExtent;
    jint boundsMaxX = halfExtent;
    jint modelMinX = model->getMinX();
    jvm::Ref<AnimFrameset> animFrameset = nullptr;
    maxX = model->getMaxX();
    minZ = model->getMinZ();
    i = model->getMaxZ();
    if (seq != nullptr) {
        jint frameId = seq->frames[frame];
        animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
        frame = frameId & 0xFFFF;
    }
    maxZ = halfExtent;
    if (adjustForAngle) {
        if ((angle > 1664) || (angle < 384)) {
            boundsMinZ -= 128;
        }
        if (angle > 1152 && angle < 1920) {
            boundsMaxX = halfExtent + 128;
        }
        if (angle > 640 && angle < 1408) {
            maxZ = halfExtent + 128;
        }
        if (angle > 128 && angle < 896) {
            minX -= 128;
        }
    }
    if (maxZ < i) {
        i = maxZ;
    }
    if (minX > modelMinX) {
        modelMinX = minX;
    }
    if (minZ < boundsMinZ) {
        minZ = boundsMinZ;
    }
    if (boundsMaxX < maxX) {
        maxX = boundsMaxX;
    }
    if (animFrameset == nullptr) {
        shadowModel = shadowModel->copyForAnimation(true, true, true);
        shadowModel->resize((maxX - modelMinX) / 2, 128, (i - minZ) / 2);
        shadowModel->translate((modelMinX + maxX) / 2, 0, (minZ + i) / 2);
    } else {
        shadowModel = [&]() -> jvm::Ref<Model> { jboolean seq1 = !animFrameset->isAlphaTransformed(frame); return shadowModel->copyForAnimation(seq1, !animFrameset->isColorTransformed(frame), true); }();
        shadowModel->resize((maxX - modelMinX) / 2, 128, (i - minZ) / 2);
        shadowModel->translate((modelMinX + maxX) / 2, 0, (minZ + i) / 2);
        shadowModel->applyShadowAnimation(animFrameset, frame);
    }
    if (angle != 0) {
        shadowModel->rotateY(angle);
    }
    if (GlRenderer::enabled) {
        jvm::Ref<GlModel> glModel = jvm::jcast<GlModel>(shadowModel);
        if ((SceneGraph::getTileHeight(Player::plane, fineX + modelMinX, minZ + fineZ) != centerHeight) || (SceneGraph::getTileHeight(Player::plane, maxX + fineX, fineZ - -i) != centerHeight)) {
            for (v = 0; v < glModel->vertexCount; v++) {
                glModel->vertexY[v] += SceneGraph::getTileHeight(Player::plane, glModel->vertexX[v] + fineX, fineZ + glModel->vertexZ[v]) - centerHeight;
            }
            glModel->bounds->valid = false;
            glModel->vertexBuffer->valid = false;
        }
    } else {
        jvm::Ref<SoftwareModel> swModel = jvm::jcast<SoftwareModel>(shadowModel);
        if ((SceneGraph::getTileHeight(Player::plane, fineX + modelMinX, fineZ - -minZ) != centerHeight) || (centerHeight != SceneGraph::getTileHeight(Player::plane, fineX + maxX, fineZ - -i))) {
            for (v = 0; v < swModel->vertexCount; v++) {
                swModel->vertexY[v] += SceneGraph::getTileHeight(Player::plane, fineX + swModel->vertexX[v], fineZ + swModel->vertexZ[v]) - centerHeight;
            }
            swModel->boundsValid = false;
        }
    }
    return shadowModel;
}

// client!hb.a (Z)V
void ShadowModelList::clear() {
    ShadowModelList::SHADOWS->clear();
}

// static initializers, in Java's textual order
void ShadowModelList::clinit() {
    SHADOWS = jvm::jnew<SoftLruHashTable>(32);
}


} // namespace rt4
