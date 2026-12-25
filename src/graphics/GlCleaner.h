#ifndef RT4_GLCLEANER_H
#define RT4_GLCLEANER_H

#include "jvm/jvm.h"

namespace rt4 {

class IntNode;
template <typename T> class LinkedList;

class GlCleaner {
public:
    static int onCardTexture;
    static Ref<LinkedList<IntNode>> pendingBufferDeletes;
    static int contextId;
    static int64_t lastGcTime;
    static int onCard2d;
    static int onCardGeometry;
    static Ref<LinkedList<IntNode>> pendingTexture2dDeletes;
    static Ref<LinkedList<IntNode>> pendingTextureDeletes;
    static Ref<LinkedList<IntNode>> pendingListDeletes;
    static JArray<int> deleteIdBatch;

    static void deleteTexture(int id, int size, int context);  // (III)V; synchronized
    static void deleteList(int id, int context);  // (II)V; synchronized
    static void clear();  // synchronized
    static void deleteBuffer(int id, int size, int context);  // (III)V; synchronized
    static void process();  // synchronized
    static void deleteTexture2d(int id, int size, int context);  // (III)V; synchronized

    static void clinit();
    static jvm::Monitor classMonitor;  // static synchronized methods
};

} // namespace rt4

#endif
