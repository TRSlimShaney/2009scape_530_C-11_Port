#ifndef RT4_TEXTUREOPVORONOI_H
#define RT4_TEXTUREOPVORONOI_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class ByteArrayNodeSecondary;
class Buffer;
template <typename T> class LruHashTable;

class TextureOpVoronoi : public TextureOp {
public:
    static Ref<LruHashTable<ByteArrayNodeSecondary>> permutationTableCache;
    static int fourthNearest;
    static int thirdNearest;
    static int nearestDistance;
    static int secondNearest;
    int outputType = 2;
    int jitter = 2048;
    int seed = 0;
    int distanceMetric = 1;
    int cellCountY = 5;
    Array<int8_t> permutationTable;
    int cellCountX = 5;
    Array<int16_t> cellOffsets;

    TextureOpVoronoi();

    static Array<int8_t> getPermutationTable(int seed);
    void initRandomOffsets();
    virtual void postDecode() override;
    virtual Array<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, Ref<Buffer> buf) override;
};

} // namespace rt4

#endif
