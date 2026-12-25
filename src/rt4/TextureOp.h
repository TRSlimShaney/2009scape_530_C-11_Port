#ifndef RT4_TEXTUREOP_H
#define RT4_TEXTUREOP_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Buffer;
class ColorImageCache;
class MonochromeImageCache;

class TextureOp : public Node {  // Java abstract class
public:
    static jvm::JArray<int> COSINE;
    static jvm::JArray<int> SINE;
    jvm::Ref<MonochromeImageCache> colorImageCache;
    int cacheHeight{};
    jvm::Ref<ColorImageCache> monochromeImageCache;
    jvm::JArray<jvm::Ref<TextureOp> > inputs;
    bool monochrome{};

    TextureOp(int inputCount, bool monochrome);
    virtual ~TextureOp();

    static void createTrigonometryTables();
    jvm::JArray<int> getChildMonochromeOutput(int inputIndex, int row);
    virtual jvm::JArray<int> getMonochromeOutput(int row);
    virtual int getRequiredTextureId();
    virtual void decode(int opcode, jvm::Ref<Buffer> buf);
    virtual void postDecode();
    virtual int getRequiredSpriteId();
    void allocateImageCache(int width, int height);
    virtual void clearImageCache();
    jvm::JArray<jvm::JArray<int> > getChildColorOutput(int row, int inputIndex);
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row);
};

} // namespace rt4

#endif
