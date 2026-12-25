#ifndef RT4_RASTERISER_H
#define RT4_RASTERISER_H

#include "jvm/jvm.h"

namespace rt4 {

class TextureProvider;

class Rasteriser : public jvm::JObject {
public:
    static int centerY;
    static jvm::Ref<TextureProvider> textureProvider;
    static int screenLowerX;
    static int screenUpperX;
    static int screenLowerY;
    static int screenUpperY;
    static int height;
    static int centerX;
    static int width;
    static jvm::JArray<int> palette;
    static jvm::JArray<int> offsets;
    static bool textureHasTransparency;
    static bool opaque;
    static bool jagged;
    static bool lowDetail;
    static float brightness;
    static bool testX;
    static int alpha;

    Rasteriser();
    virtual ~Rasteriser();

    static void prepare();
    static void fillTexturedTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int colorA, int colorB, int colorC, int viewXA, int viewXB, int viewXC, int viewYA, int viewYB, int viewYC, int viewZA, int viewZB, int viewZC, int textureId);
    static void setBrightness(float brightness);
    static void fillTexturedAlphaTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int colorA, int colorB, int colorC, int viewXA, int viewXB, int viewXC, int viewYA, int viewYB, int viewYC, int viewZA, int viewZB, int viewZC, int textureId);
    static int getOffsetRemainder();
    static void unpackTextures(jvm::Ref<TextureProvider> provider);
    static void prepareOffsets();
    static void drawTexturedAlphaScanline(jvm::JArray<int> dst, jvm::JArray<int> texels, int offset, int xA, int xB, int lightnessA, int lightnessB, int verticalA, int verticalB, int verticalC, int horizontalA, int horizontalB, int horizontalC);
    static void drawTexturedScanline(jvm::JArray<int> dst, jvm::JArray<int> texels, int offset, int xA, int xB, int lightnessA, int lightnessB, int verticalA, int verticalB, int verticalC, int horizontalA, int horizontalB, int horizontalC);
    static void fillTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int color);
    static void setBounds(int right, int bottom);
    static void drawGouraudScanline(jvm::JArray<int> pixels, int offset, int xA, int xB, int colorA, int colorStep);
    static void fillSpriteTriangle(jvm::JArray<int8_t> dst, int yA, int yB, int yC, int xA, int xB, int xC, int stride);
    static void testPoints(int a, int b, int c);
    static void drawScanline(jvm::JArray<int> pixels, int offset, int color, int xA, int xB);
    static void calculateBrightness();
    static void prepareOffsets(int left, int top, int right, int bottom);
    static void randBrightness(float start);
    static int getOffset();
    static void fillGouraudTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int colorA, int colorB, int colorC);
    static void drawSpriteScanline(jvm::JArray<int8_t> dst, int off, int yB, int yC);

    static void clinit();
};

} // namespace rt4

#endif
