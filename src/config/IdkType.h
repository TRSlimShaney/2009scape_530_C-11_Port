#ifndef RT4_IDKTYPE_H
#define RT4_IDKTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;
class RawModel;

class IdkType : public ConfigType {
public:
    JArray<int16_t> recol_d;
    JArray<int16_t> recol_s;
    JArray<int16_t> retex_d;
    JArray<int16_t> retex_s;
    JArray<int> model;
    JArray<int> head;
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
