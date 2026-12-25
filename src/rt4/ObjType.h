#ifndef RT4_OBJTYPE_H
#define RT4_OBJTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class HashTable;
class JagString;
class Model;
class RawModel;
class SeqType;
class SoftwareModel;

class ObjType : public jvm::JObject {
public:
    class Opcodes : public jvm::JObject {
    public:
        static constexpr int model = 1;
        static constexpr int name = 2;
        static constexpr int zoom2d = 4;
        static constexpr int xan2d = 5;
        static constexpr int yan2d = 6;
        static constexpr int xof2d = 7;
        static constexpr int yof2d = 8;
        static constexpr int stackable_yes = 11;
        static constexpr int cost = 12;
        static constexpr int members = 16;
        static constexpr int manwear = 23;
        static constexpr int manwear2 = 24;
        static constexpr int womanwear = 25;
        static constexpr int womanwear2 = 26;
        static constexpr int op1 = 30;
        static constexpr int op5 = 34;
        static constexpr int iop1 = 35;
        static constexpr int iop5 = 39;
        static constexpr int recol = 40;
        static constexpr int retex = 41;
        static constexpr int stockmarket_yes = 65;
        static constexpr int manwear3 = 78;
        static constexpr int womanwear3 = 79;
        static constexpr int manhead = 90;
        static constexpr int womanhead = 91;
        static constexpr int manhead2 = 92;
        static constexpr int womanhead2 = 93;
        static constexpr int zan2d = 95;
        static constexpr int certlink = 97;
        static constexpr int certtemplate = 98;
        static constexpr int countobj1 = 100;
        static constexpr int countobj10 = 109;
        static constexpr int resizex = 110;
        static constexpr int resizey = 111;
        static constexpr int resizez = 112;
        static constexpr int ambient = 113;
        static constexpr int contrast = 114;
        static constexpr int team = 115;
        static constexpr int params = 249;

        Opcodes();
        virtual ~Opcodes();

    };

    jvm::JArray<int16_t> retex_d;
    int model{};
    jvm::JArray<int16_t> retex_s;
    jvm::JArray<int> countco;
    jvm::JArray<int16_t> recol_d;
    jvm::JArray<int16_t> recol_s;
    jvm::JArray<int8_t> recol_p;
    int id{};
    jvm::Ref<HashTable> params;
    jvm::JArray<int> countobj;
    int cursor2 = -1;
    int womanwear3 = -1;
    int cost = 1;
    int womanhead2 = -1;
    int manWearXOff = 0;
    int womanhead = -1;
    int team = 0;
    static jvm::Ref<JagString> DEFAULT_NAME;
    jvm::Ref<JagString> name;
    int manWearZOff = 0;
    int ambient = 0;
    int manwear3 = -1;
    int manhead2 = -1;
    int certtemplate = -1;
    int womanWearXOff = 0;
    int resizeY = 128;
    int cursor1Op = -1;
    int cursor1 = -1;
    int zAngle2D = 0;
    int lentTemplate = -1;
    int lentLink = -1;
    int womanwear = -1;
    int manwear2 = -1;
    int yOffset2D = 0;
    int xAngle2D = 0;
    int yAngle2D = 0;
    int dummyItem = 0;
    int stackable = 0;
    int certlink = -1;
    int womanwear2 = -1;
    int cursor2Op = -1;
    int resizeZ = 128;
    bool members = false;
    int womanWearZOff = 0;
    int xOffset2D = 0;
    int manhead = -1;
    int womanWearYOff = 0;
    int manwear = -1;
    jvm::JArray<jvm::Ref<JagString> > ops;
    int resizeX = 128;
    int contrast = 0;
    int manWearYOff = 0;
    jvm::JArray<jvm::Ref<JagString> > iops;
    int zoom2d = 2000;
    bool stockMarket = false;

    ObjType();
    virtual ~ObjType();

    jvm::Ref<ObjType> getCountVariant(int count);
    void decode(jvm::Ref<Buffer> buffer);
    void postDecode();
    void decode(jvm::Ref<Buffer> buffer, int opcode);
    int getParam(int defaultValue, int id);
    jvm::Ref<JagString> getParam(jvm::Ref<JagString> defaultValue, int id);
    void generateCertificate(jvm::Ref<ObjType> link, jvm::Ref<ObjType> template_);
    void generateLent(jvm::Ref<ObjType> link, jvm::Ref<ObjType> template_);
    bool isHeadModelReady(bool female);
    bool isWearModelReady(bool female);
    jvm::Ref<Model> getModel(int nextFrame, int tweenDelta, jvm::Ref<SeqType> seqType, int count, int frame);
    jvm::Ref<SoftwareModel> getInvModel();
    jvm::Ref<RawModel> getHeadModel(bool female);
    jvm::Ref<RawModel> getBodyModel(bool female);

    static void clinit();
};

} // namespace rt4

#endif
