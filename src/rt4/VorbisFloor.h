#ifndef RT4_VORBISFLOOR_H
#define RT4_VORBISFLOOR_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisFloor : public jvm::JObject {
public:
    static jvm::JArray<int> RANGES;
    static jvm::JArray<float> INVERSE_DB_TABLE;
    static jvm::JArray<bool> step2Flag;
    static jvm::JArray<int> currentXList;
    static jvm::JArray<int> y;
    jvm::JArray<int> classList;
    jvm::JArray<int> classDimensions;
    jvm::JArray<int> subclasses;
    jvm::JArray<int> classMasterBooks;
    jvm::JArray<jvm::JArray<int> > subclassBooks;
    int multiplier{};
    jvm::JArray<int> xList;

    VorbisFloor();
    virtual ~VorbisFloor();

    static int lowNeighbour(jvm::JArray<int> xList, int index);
    static int highNeighbour(jvm::JArray<int> xList, int index);
    void renderLine(int x0, int y0, int x1, int y1, jvm::JArray<float> output, int limit);
    void sort(int low, int high);
    int renderPoint(int x0, int y0, int x1, int y1, int x);
    void synthesize(jvm::JArray<float> output, int blockSize);
    bool decodePacket();

    static void clinit();
};

} // namespace rt4

#endif
