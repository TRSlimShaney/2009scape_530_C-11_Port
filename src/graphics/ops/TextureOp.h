#ifndef RT4_TEXTUREOP_H
#define RT4_TEXTUREOP_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class Buffer;
class ColorImageCache;
class MonochromeImageCache;

class TextureOp : public Node {  // Java abstract class
public:
    static Array<int> COSINE;
    static Array<int> SINE;
    Ref<MonochromeImageCache> colorImageCache;
    int cacheHeight{};
    Ref<ColorImageCache> monochromeImageCache;
    Array<Ref<TextureOp>> inputs;
    bool monochrome{};

    TextureOp(int inputCount, bool monochrome);
    virtual ~TextureOp();

    static void createTrigonometryTables();
    Array<int> getChildMonochromeOutput(int inputIndex, int row);
    virtual Array<int> getMonochromeOutput(int row);
    virtual int getRequiredTextureId();
    virtual void decode(int opcode, Ref<Buffer> buf);
    virtual void postDecode();
    virtual int getRequiredSpriteId();
    void allocateImageCache(int width, int height);
    virtual void clearImageCache();
    Array<Array<int>> getChildColorOutput(int row, int inputIndex);
    virtual Array<Array<int>> getColorOutput(int row);
};

} // namespace rt4

#endif
