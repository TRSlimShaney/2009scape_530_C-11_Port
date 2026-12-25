#ifndef RT4_IDKTYPE_H
#define RT4_IDKTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class RawModel;

class IdkType : public jvm::JObject {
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
    virtual ~IdkType();

    virtual Ref<RawModel> getHeadModel();
    virtual bool isBodyModelReady();
    void decode(Ref<Buffer> buffer, int opcode);
    virtual Ref<RawModel> getBodyModel();
    virtual bool isHeadModelReady();
    virtual void decode(Ref<Buffer> buffer);
};

} // namespace rt4

#endif
