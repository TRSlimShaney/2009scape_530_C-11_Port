#ifndef RT4_IDKTYPE_H
#define RT4_IDKTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class RawModel;

class IdkType : public jvm::JObject {
public:
    jvm::JArray<int16_t> recol_d;
    jvm::JArray<int16_t> recol_s;
    jvm::JArray<int16_t> retex_d;
    jvm::JArray<int16_t> retex_s;
    jvm::JArray<int> model;
    jvm::JArray<int> head;
    int feature = -1;
    bool disable = false;

    IdkType();
    virtual ~IdkType();

    virtual jvm::Ref<RawModel> getHeadModel();
    virtual bool isBodyModelReady();
    void decode(jvm::Ref<Buffer> buffer, int opcode);
    virtual jvm::Ref<RawModel> getBodyModel();
    virtual bool isHeadModelReady();
    virtual void decode(jvm::Ref<Buffer> buffer);
};

} // namespace rt4

#endif
