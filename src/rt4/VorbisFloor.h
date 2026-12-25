#ifndef RT4_VORBISFLOOR_H
#define RT4_VORBISFLOOR_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisFloor : public jvm::JObject {
public:
    static JArray<int> RANGES;
    static JArray<float> INVERSE_DB_TABLE;
    static JArray<bool> step2Flag;
    static JArray<int> currentXList;
    static JArray<int> y;
    JArray<int> classList;
    JArray<int> classDimensions;
    JArray<int> subclasses;
    JArray<int> classMasterBooks;
    JArray<JArray<int>> subclassBooks;
    int multiplier{};
    JArray<int> xList;

    VorbisFloor();
    virtual ~VorbisFloor();

    static int lowNeighbour(JArray<int> xList, int index);
    static int highNeighbour(JArray<int> xList, int index);
    void renderLine(int x0, int y0, int x1, int y1, JArray<float> output, int limit);
    void sort(int low, int high);
    int renderPoint(int x0, int y0, int x1, int y1, int x);
    void synthesize(JArray<float> output, int blockSize);
    bool decodePacket();

    static void clinit();
};

} // namespace rt4

#endif
