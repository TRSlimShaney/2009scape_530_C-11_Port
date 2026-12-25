#ifndef RT4_GLCLEANER_H
#define RT4_GLCLEANER_H

#include "jvm/jvm.h"

namespace rt4 {

class LinkedList;

class GlCleaner : public jvm::JObject {
public:
    static int onCardTexture;
    static Ref<LinkedList> pendingBufferDeletes;
    static int contextId;
    static int64_t lastGcTime;
    static int onCard2d;
    static int onCardGeometry;
    static Ref<LinkedList> pendingTexture2dDeletes;
    static Ref<LinkedList> pendingTextureDeletes;
    static Ref<LinkedList> pendingListDeletes;
    static JArray<int> deleteIdBatch;

    GlCleaner();
    virtual ~GlCleaner();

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
