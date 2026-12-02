// rt4/GlCleaner.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlCleaner.h"

#include "rt4/GlRenderer.h"
#include "rt4/IntNode.h"
#include "rt4/LinkedList.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlCleaner -------------------------------------------------------------

jint GlCleaner::onCardTexture = 0;
jvm::Ref<LinkedList> GlCleaner::pendingBufferDeletes;
jint GlCleaner::contextId = 0;
jlong GlCleaner::lastGcTime = INT64_C(0);
jint GlCleaner::onCard2d = 0;
jint GlCleaner::onCardGeometry = 0;
jvm::Ref<LinkedList> GlCleaner::pendingTexture2dDeletes;
jvm::Ref<LinkedList> GlCleaner::pendingTextureDeletes;
jvm::Ref<LinkedList> GlCleaner::pendingListDeletes;
jvm::JArray<jint> GlCleaner::deleteIdBatch;
jvm::Monitor GlCleaner::classMonitor;

GlCleaner::GlCleaner() {
}

GlCleaner::~GlCleaner() {
}

// client!fa.a (III)V
void GlCleaner::deleteTexture(jint id, jint size, jint context) {
    JSYNCHRONIZED(classMonitor);
    if (context == GlCleaner::contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>(size);
        node->key = (jlong)id;
        GlCleaner::pendingTextureDeletes->addTail(node);
    }
}

// client!fa.a (II)V
void GlCleaner::deleteList(jint id, jint context) {
    JSYNCHRONIZED(classMonitor);
    if (context == GlCleaner::contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>();
        node->key = (jlong)id;
        GlCleaner::pendingListDeletes->addTail(node);
    }
}

// client!fa.b ()V
void GlCleaner::clear() {
    JSYNCHRONIZED(classMonitor);
    GlCleaner::contextId++;
    GlCleaner::pendingBufferDeletes->clear();
    GlCleaner::pendingTexture2dDeletes->clear();
    GlCleaner::pendingTextureDeletes->clear();
    GlCleaner::pendingListDeletes->clear();
    GlCleaner::onCardGeometry = 0;
    GlCleaner::onCard2d = 0;
    GlCleaner::onCardTexture = 0;
}

// client!fa.b (III)V
void GlCleaner::deleteBuffer(jint id, jint size, jint context) {
    JSYNCHRONIZED(classMonitor);
    if (context == GlCleaner::contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>(size);
        node->key = (jlong)id;
        GlCleaner::pendingBufferDeletes->addTail(node);
    }
}

// client!fa.c ()V
void GlCleaner::process() {
    // synchronized: JSYNCHRONIZED(classMonitor);
    RT4_NOT_PORTED("GlCleaner.process()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        int count = 0;
        while (true) {
            IntNode node = (IntNode) pendingBufferDeletes.removeHead();
            if (node == null) {
                if (count > 0) {
                    gl.glDeleteBuffers(count, deleteIdBatch, 0);
                    count = 0;
                }
                while (true) {
                    node = (IntNode) pendingTexture2dDeletes.removeHead();
                    if (node == null) {
                        while (true) {
                            node = (IntNode) pendingTextureDeletes.removeHead();
                            if (node == null) {
                                if (count > 0) {
                                    gl.glDeleteTextures(count, deleteIdBatch, 0);
                                }
                                while (true) {
                                    node = (IntNode) pendingListDeletes.removeHead();
                                    if (node == null) {
                                        if (onCardGeometry + onCard2d + onCardTexture > 100663296 && MonotonicClock.currentTimeMillis() > lastGcTime + 60000L) {
                                            System.gc();
                                            lastGcTime = MonotonicClock.currentTimeMillis();
                                        }
                                        return;
                                    }
                                    int listId = (int) node.key;
                                    gl.glDeleteLists(listId, 1);
                                }
                            }
                            deleteIdBatch[count++] = (int) node.key;
                            onCardTexture -= node.value;
                            if (count == 1000) {
                                gl.glDeleteTextures(count, deleteIdBatch, 0);
                                count = 0;
                            }
                        }
                    }
                    deleteIdBatch[count++] = (int) node.key;
                    onCard2d -= node.value;
                    if (count == 1000) {
                        gl.glDeleteTextures(count, deleteIdBatch, 0);
                        count = 0;
                    }
                }
            }
            deleteIdBatch[count++] = (int) node.key;
            onCardGeometry -= node.value;
            if (count == 1000) {
                gl.glDeleteBuffers(count, deleteIdBatch, 0);
                count = 0;
            }
        }
    }
    */
}

// client!fa.c (III)V
void GlCleaner::deleteTexture2d(jint id, jint size, jint context) {
    JSYNCHRONIZED(classMonitor);
    if (context == GlCleaner::contextId) {
        jvm::Ref<IntNode> node = jvm::jnew<IntNode>(size);
        node->key = (jlong)id;
        GlCleaner::pendingTexture2dDeletes->addTail(node);
    }
}

// static initializers, in Java's textual order
void GlCleaner::clinit() {
    pendingBufferDeletes = jvm::jnew<LinkedList>();
    pendingTexture2dDeletes = jvm::jnew<LinkedList>();
    pendingTextureDeletes = jvm::jnew<LinkedList>();
    pendingListDeletes = jvm::jnew<LinkedList>();
    deleteIdBatch = jvm::JArray<jint>(1000);
}


} // namespace rt4
