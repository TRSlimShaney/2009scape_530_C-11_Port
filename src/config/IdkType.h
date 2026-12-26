#ifndef RT4_IDKTYPE_H
#define RT4_IDKTYPE_H

#include <cstdint>

#include "config/ConfigType.h"
#include "core/Array.h"

namespace rt4 {

class Buffer;
class RawModel;

class IdkType : public ConfigType {
public:
    Array<int16_t> recol_d;
    Array<int16_t> recol_s;
    Array<int16_t> retex_d;
    Array<int16_t> retex_s;
    Array<int> model;
    Array<int> head;
    int feature = -1;
    bool disable = false;

    IdkType();

    Ref<RawModel> getHeadModel();
    bool isBodyModelReady();
    Ref<RawModel> getBodyModel();
    bool isHeadModelReady();

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
