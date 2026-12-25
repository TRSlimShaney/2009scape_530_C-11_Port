#include "graphics/GlCleaner.h"

#include "core/IntNode.h"
#include "core/LinkedList.h"
#include "core/MonotonicClock.h"
#include "core/Node.h"
#include "graphics/GlRenderer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

int GlCleaner::onCardTexture = 0;
Ref<LinkedList<IntNode>> GlCleaner::pendingBufferDeletes = makeRef<LinkedList<IntNode>>();
int GlCleaner::contextId = 0;
int64_t GlCleaner::lastGcTime = INT64_C(0);
int GlCleaner::onCard2d = 0;
int GlCleaner::onCardGeometry = 0;
Ref<LinkedList<IntNode>> GlCleaner::pendingTexture2dDeletes = makeRef<LinkedList<IntNode>>();
Ref<LinkedList<IntNode>> GlCleaner::pendingTextureDeletes = makeRef<LinkedList<IntNode>>();
Ref<LinkedList<IntNode>> GlCleaner::pendingListDeletes = makeRef<LinkedList<IntNode>>();
Array<int> GlCleaner::deleteIdBatch = Array<int>(1000);
jvm::Monitor GlCleaner::classMonitor;

void GlCleaner::deleteTexture(int id, int size, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        Ref<IntNode> node = makeRef<IntNode>(size);
        node->key = (int64_t)id;
        pendingTextureDeletes->addTail(node);
    }
}

void GlCleaner::deleteList(int id, int context) {
    JSYNCHRONIZED(classMonitor);
    if (context == contextId) {
        Ref<IntNode> node = makeRef<IntNode>();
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
        Ref<IntNode> node = makeRef<IntNode>(size);
        node->key = (int64_t)id;
        pendingBufferDeletes->addTail(node);
    }
}

void GlCleaner::process() {
    JSYNCHRONIZED(classMonitor);
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    int count = 0;
    while (true) {
        Ref<IntNode> node = pendingBufferDeletes->removeHead();
        if (node == nullptr) {
            if (count > 0) {
                gl->glDeleteBuffers(count, deleteIdBatch, 0);
                count = 0;
            }
            while (true) {
                node = pendingTexture2dDeletes->removeHead();
                if (node == nullptr) {
                    while (true) {
                        node = pendingTextureDeletes->removeHead();
                        if (node == nullptr) {
                            if (count > 0) {
                                gl->glDeleteTextures(count, deleteIdBatch, 0);
                            }
                            while (true) {
                                node = pendingListDeletes->removeHead();
                                if (node == nullptr) {
                                    if (onCardGeometry + onCard2d + onCardTexture > 100663296 && MonotonicClock::currentTimeMillis() > lastGcTime + INT64_C(60000)) {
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
        Ref<IntNode> node = makeRef<IntNode>(size);
        node->key = (int64_t)id;
        pendingTexture2dDeletes->addTail(node);
    }
}

} // namespace rt4
