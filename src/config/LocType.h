#ifndef RT4_LOCTYPE_H
#define RT4_LOCTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;
class Buffer;
class GlModel;
template <typename T> class HashTable;
class JagString;
class LocEntity;
class RawModel;
class SeqType;
class SoftwareIndexedSprite;

class LocType : public jvm::JObject {
public:
    static constexpr int WALL_STRAIGHT = 0;
    static constexpr int WALL_DIAGONALCORNER = 1;
    static constexpr int WALL_L = 2;
    static constexpr int WALL_SQUARECORNER = 3;
    static constexpr int WALL_DIAGONAL = 9;
    static constexpr int WALLDECOR_STRAIGHT_XOFFSET = 4;
    static constexpr int WALLDECOR_STRAIGHT_YOFFSET = 5;
    static constexpr int WALLDECOR_DIAGONAL_XOFFSET = 6;
    static constexpr int WALLDECOR_DIAGONAL_YOFFSET = 7;
    static constexpr int WALLDECOR_DIAGONAL_BOTH = 8;
    static constexpr int ROOF_STRAIGHT = 12;
    static constexpr int ROOF_DIAGONAL_WITH_ROOFEDGE = 13;
    static constexpr int ROOF_DIAGONAL = 14;
    static constexpr int ROOF_L_CONCAVE = 15;
    static constexpr int ROOF_L_CONVEX = 16;
    static constexpr int ROOF_FLAT = 17;
    static constexpr int ROOFEDGE_STRAIGHT = 18;
    static constexpr int ROOFEDGE_DIAGONALCORNER = 19;
    static constexpr int ROOFEDGE_L = 20;
    static constexpr int ROOFEDGE_SQUARECORNER = 21;
    static constexpr int CENTREPIECE_STRAIGHT = 10;
    static constexpr int CENTREPIECE_DIAGONAL = 11;
    static constexpr int GROUNDDECOR = 22;
    static JArray<Ref<RawModel>> tempModels;
    static Ref<LocEntity> tempLocEntity;
    JArray<int16_t> retex_s;
    JArray<int16_t> recol_s;
    JArray<int> shapes;
    JArray<int16_t> retex_d;
    Ref<HashTable<Node>> params;
    JArray<int16_t> recol_d;
    JArray<int8_t> recol_p;
    JArray<int> models;
    JArray<int> multiLocs;
    int id{};
    JArray<int> bgsounds;
    int width = 1;
    bool forcedecor = false;
    int length = 1;
    bool clipped = false;
    int ambient = 0;
    static Ref<JagString> DEFAULT_NAME;
    Ref<JagString> name;
    bool castshadow = true;
    int cursor1Op = -1;
    int bgsoundmax = 0;
    int mapscene = -1;
    int8_t hillskewType = (int8_t)0;
    bool members = false;
    int cursor1 = -1;
    int xoff = 0;
    int bgsoundmin = 0;
    int mapfunction = -1;
    bool dynamic = false;
    int cursor2Op = -1;
    int16_t hillskewAmount = (int16_t)(-1);
    int resizez = 128;
    JArray<Ref<JagString>> ops;
    int resizex = 128;
    bool allowrandomizedanimation = true;
    int resizey = 128;
    bool breakroutefinding = false;
    int interactable = -1;
    bool render = false;
    bool active = true;
    int multiLocVarp = -1;
    int cursor2 = -1;
    int blocksides = 0;
    bool blockrange = true;
    int zoff = 0;
    int mapSceneAngleOffset = 0;
    int walloff = 16;
    bool mapSceneRotated = false;
    int yoff = 0;
    int bgsoundrange = 0;
    int contrast = 0;
    int anim = -1;
    bool hasanimation = false;
    int bgsound = -1;
    int blockwalk = 2;
    bool mirror = false;
    int multiLocVarbit = -1;
    int supportitems = -1;
    bool computeVertexColors = false;
    bool occlude = false;

    LocType();
    virtual ~LocType();

    virtual bool isReady(int shape);
    virtual Ref<LocType> getMultiLoc();
    Ref<RawModel> getRawModel(int rotation, int shape);
    virtual void postDecode();
    virtual bool hasAreaSound();
    virtual int getParam(int defaultValue, int key);
    virtual void decode(Ref<Buffer> buffer);
    void decode(Ref<Buffer> buffer, int opcode);
    virtual bool isReady();
    Ref<GlModel> getGlModel(int rotation, bool animated, int shape);
    virtual Ref<LocEntity> getStaticEntity(int rotation, int tileX, JArray<JArray<int>> heightmap, int shape, int tileY, JArray<JArray<int>> overlayHeightmap, bool shareLight, Ref<SoftwareIndexedSprite> shadowSprite, bool castShadow, int plane);
    virtual Ref<LocEntity> getAnimatedEntity(int plane, int tileX, Ref<SoftwareIndexedSprite> shadowSprite, int tileY, Ref<SeqType> seqType, int rotation, JArray<JArray<int>> heightmap, bool castShadow, int currentFrame, JArray<JArray<int>> overlayHeightmap, int delayClock, int shape, int tweenFrame);
    virtual Ref<JagString> getParam(Ref<JagString> defaultValue, int key);

    static void clinit();
};

} // namespace rt4

#endif
