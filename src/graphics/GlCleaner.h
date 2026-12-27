#ifndef RT4_GLCLEANER_H
#define RT4_GLCLEANER_H

namespace rt4 {

// Deletes OpenGL's objects on the thread that draws, whichever thread lets go of them, and counts the
// bytes they take.
class GlCleaner {
public:
    // Counts up when the OpenGL context goes, and with it all its objects.
    int contextId = 0;
    int onCardTexture = 0;
    int onCard2d = 0;
    int onCardGeometry = 0;

    // context: contextId when the object was made. Its bytes are taken off the count by process.
    void deleteTexture(int id, int size, int context);
    void deleteTexture2d(int id, int size, int context);
    void deleteBuffer(int id, int size, int context);
    void deleteList(int id, int context);
    void process();
    void clear();
};

} // namespace rt4

#endif
