#ifndef RT4_TEXTUREOPVORONOI_H
#define RT4_TEXTUREOPVORONOI_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;
class LruHashTable;

class TextureOpVoronoi : public TextureOp {
public:
    static jvm::Ref<LruHashTable> permutationTableCache;
    static int fourthNearest;
    static int thirdNearest;
    static int nearestDistance;
    static int secondNearest;
    int outputType = 2;
    int jitter = 2048;
    int seed = 0;
    int distanceMetric = 1;
    int cellCountY = 5;
    jvm::JArray<int8_t> permutationTable;
    int cellCountX = 5;
    jvm::JArray<int16_t> cellOffsets;

    TextureOpVoronoi();
    virtual ~TextureOpVoronoi();

    static jvm::JArray<int8_t> getPermutationTable(int seed);
    void initRandomOffsets();
    virtual void postDecode() override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;

    static void clinit();
};

} // namespace rt4

#endif
