#ifndef RT4_TEXTUREOPCURVE_H
#define RT4_TEXTUREOPCURVE_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpCurve : public TextureOp {
public:
    Array<int> lastMarker;
    Array<int> firstMarker;
    Array<Array<int>> markers;
    Array<int16_t> lookupTable;
    int interpolationMode = 0;

    TextureOpCurve();

    void buildLookupTable();
    virtual Array<int> getMonochromeOutput(int row) override;
    virtual void postDecode() override;
    void initExtrapolationMarkers();
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    Array<int> getMarker(int index);
};

} // namespace rt4

#endif
