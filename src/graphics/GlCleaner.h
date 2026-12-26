#ifndef RT4_GLCLEANER_H
#define RT4_GLCLEANER_H

namespace rt4 {

// Deletes OpenGL's objects on the thread that draws, whichever thread lets go of them, and counts the
// bytes they take.
class GlCleaner {
public:
    // Counts up when the OpenGL context goes, and with it all its objects.
    static int contextId;
    static int onCardTexture;
    static int onCard2d;
    static int onCardGeometry;

    // context: contextId when the object was made. Its bytes are taken off the count by process.
    static void deleteTexture(int id, int size, int context);
    static void deleteTexture2d(int id, int size, int context);
    static void deleteBuffer(int id, int size, int context);
    static void deleteList(int id, int context);
    static void process();
    static void clear();
};

} // namespace rt4

#endif
