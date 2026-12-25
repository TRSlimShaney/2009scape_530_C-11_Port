#ifndef RT4_TEXTUREOPCURVE_H
#define RT4_TEXTUREOPCURVE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpCurve : public TextureOp {
public:
    JArray<int> lastMarker;
    JArray<int> firstMarker;
    JArray<JArray<int>> markers;
    JArray<int16_t> lookupTable;
    int interpolationMode = 0;

    TextureOpCurve();
    virtual ~TextureOpCurve();

    void buildLookupTable();
    virtual JArray<int> getMonochromeOutput(int row) override;
    virtual void postDecode() override;
    void initExtrapolationMarkers();
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    JArray<int> getMarker(int index);
};

} // namespace rt4

#endif
