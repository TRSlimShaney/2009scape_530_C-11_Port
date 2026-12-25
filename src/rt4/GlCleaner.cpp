#include "rt4/GlCleaner.h"

#include "rt4/GlRenderer.h"
#include "rt4/IntNode.h"
#include "rt4/LinkedList.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

int GlCleaner::onCardTexture = 0;
Ref<LinkedList> GlCleaner::pendingBufferDeletes;
int GlCleaner::contextId = 0;
int64_t GlCleaner::lastGcTime = INT64_C(0);
int GlCleaner::onCard2d = 0;
int GlCleaner::onCardGeometry = 0;
Ref<LinkedList> GlCleaner::pendingTexture2dDeletes;
Ref<LinkedList> GlCleaner::pendingTextureDeletes;
Ref<LinkedList> GlCleaner::pendingListDeletes;
JArray<int> GlCleaner::deleteIdBatch;
jvm::Monitor GlCleaner::classMonitor;

GlCleaner::GlCleaner() {
}

GlCleaner::~GlCleaner() {
}

void GlCleaner::deleteTexture(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        Ref<IntNode> node = jnew<IntNode>(size);
        node->key = (int64_t)id;
        pendingTextureDeletes->addTail(node);
    }
}

void GlCleaner::deleteList(int id, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        Ref<IntNode> node = jnew<IntNode>();
        node->key = (int64_t)id;
        pendingListDeletes->addTail(node);
    }
}

void GlCleaner::clear() {
    JSYNCHRONIZED(classMonitor);
    contextId++;
    pendingBufferDeletes->clear();
    pendingTexture2dDeletes->clear();
    pendingTextureDeletes->clear();
    pendingListDeletes->clear();
    onCardGeometry = 0;
    onCard2d = 0;
    onCardTexture = 0;
}

void GlCleaner::deleteBuffer(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        Ref<IntNode> node = jnew<IntNode>(size);
        node->key = (int64_t)id;
        pendingBufferDeletes->addTail(node);
    }
}

void GlCleaner::process() {
    JSYNCHRONIZED(classMonitor);
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    int count = 0;
    while (true) {
        Ref<IntNode> node = jcast<IntNode>(pendingBufferDeletes->removeHead());
        if (node == nullptr) {
            if (count > 0) {
                gl->glDeleteBuffers(count, deleteIdBatch, 0);
                count = 0;
            }
            while (true) {
                node = jcast<IntNode>(pendingTexture2dDeletes->removeHead());
                if (node == nullptr) {
                    while (true) {
                        node = jcast<IntNode>(pendingTextureDeletes->removeHead());
                        if (node == nullptr) {
                            if (count > 0) {
                                gl->glDeleteTextures(count, deleteIdBatch, 0);
                            }
                            while (true) {
                                node = jcast<IntNode>(pendingListDeletes->removeHead());
                                if (node == nullptr) {
                                    if (onCardGeometry + onCard2d + onCardTexture > 100663296 && MonotonicClock::currentTimeMillis() > lastGcTime + INT64_C(60000)) {
                                        (void)0;
                                        lastGcTime = MonotonicClock::currentTimeMillis();
                                    }
                                    return;
                                }
                                int listId = (int)node->key;
                                gl->glDeleteLists(listId, 1);
                            }
                        }
                        deleteIdBatch[count++] = (int)node->key;
                        onCardTexture -= node->value;
                        if (count == 1000) {
                            gl->glDeleteTextures(count, deleteIdBatch, 0);
                            count = 0;
                        }
                    }
                }
                deleteIdBatch[count++] = (int)node->key;
                onCard2d -= node->value;
                if (count == 1000) {
                    gl->glDeleteTextures(count, deleteIdBatch, 0);
                    count = 0;
                }
            }
        }
        deleteIdBatch[count++] = (int)node->key;
        onCardGeometry -= node->value;
        if (count == 1000) {
            gl->glDeleteBuffers(count, deleteIdBatch, 0);
            count = 0;
        }
    }
}

void GlCleaner::deleteTexture2d(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        Ref<IntNode> node = jnew<IntNode>(size);
        node->key = (int64_t)id;
        pendingTexture2dDeletes->addTail(node);
    }
}

// static initializers, in Java's textual order
void GlCleaner::clinit() {
    pendingBufferDeletes = jnew<LinkedList>();
    pendingTexture2dDeletes = jnew<LinkedList>();
    pendingTextureDeletes = jnew<LinkedList>();
    pendingListDeletes = jnew<LinkedList>();
    deleteIdBatch = JArray<int>(1000);
}

} // namespace rt4
