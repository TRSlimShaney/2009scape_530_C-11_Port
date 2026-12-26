#ifndef RT4_IDKTYPE_H
#define RT4_IDKTYPE_H

#include "config/ConfigType.h"
#include "config/ModelColors.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Buffer;
class RawModel;

// "Identity kit": a part of the body that a player can choose, such as hair or legs.
class IdkType : public ConfigType {
public:
    int feature = -1;  // which part it is, and of a man or a woman
    bool disable = false;
    UniqueArray<int> models;
    UniqueArray<int> headModels{-1, -1, -1, -1, -1};
    ModelColors colors;

    // Both also start to load what is missing.
    bool isBodyModelReady() const;
    bool isHeadModelReady() const;
    Ref<RawModel> getBodyModel() const;
    Ref<RawModel> getHeadModel() const;

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
