#ifndef RT4_VORBISFLOOR_H
#define RT4_VORBISFLOOR_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisFloor : public Object {
public:
    static Array<int> RANGES;
    static Array<float> INVERSE_DB_TABLE;
    static Array<bool> step2Flag;
    static Array<int> currentXList;
    static Array<int> y;
    Array<int> classList;
    Array<int> classDimensions;
    Array<int> subclasses;
    Array<int> classMasterBooks;
    Array<Array<int>> subclassBooks;
    int multiplier{};
    Array<int> xList;

    VorbisFloor();

    static int lowNeighbour(Array<int> xList, int index);
    static int highNeighbour(Array<int> xList, int index);
    void renderLine(int x0, int y0, int x1, int y1, Array<float> output, int limit);
    void sort(int low, int high);
    int renderPoint(int x0, int y0, int x1, int y1, int x);
    void synthesize(Array<float> output, int blockSize);
    bool decodePacket();
};

} // namespace rt4

#endif
