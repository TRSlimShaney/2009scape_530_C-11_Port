#ifndef RT4_OBJTYPE_H
#define RT4_OBJTYPE_H

#include "config/ConfigType.h"
#include "config/ModelColors.h"
#include "config/ParamTable.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Buffer;
class Model;
class RawModel;
class SeqType;
class SoftwareModel;

// An item: carried, worn or on the ground.
class ObjType : public ConfigType {
public:
    // The models it adds to someone who wears it, or -1
    struct Worn {
        int body[3];
        int head[2];
        int x, y, z;  // moves the ones of the body
    };

    ObjType();

    Text name = "null";
    ParamTable params;
    int cost = 1;
    int stackable = 0;
    bool members = false;
    bool stockMarket = false;
    int team = 0;
    int dummyItem = 0;

    // What can be done with it on the ground, and in an interface
    UniqueArray<Text> ops, iops;
    int cursor1Op = -1, cursor1 = -1;
    int cursor2Op = -1, cursor2 = -1;

    // How it looks
    int model = 0;
    ModelColors colors;
    int resizeX = 128, resizeY = 128, resizeZ = 128;
    int ambient = 0, contrast = 0;
    Worn man, woman;

    // How its picture is made
    int zoom2d = 2000;
    int xAngle2D = 0, yAngle2D = 0, zAngle2D = 0;
    int xOffset2D = 0, yOffset2D = 0;

    // The item to show instead for a stack of at least so many (0: unused)
    UniqueArray<int> countobj, countco;

    // A bank note, or a thing that was lent: the item it stands for, and the one that has the looks of all these
    int certlink = -1, certtemplate = -1;
    int lentLink = -1, lentTemplate = -1;

    Ref<ObjType> getCountVariant(Client& client, int count);
    void makeCertificate(const ObjType& link, const ObjType& looks);
    void makeLent(const ObjType& link, const ObjType& looks);

    // On the ground or in an interface; null as long as it isn't loaded
    Ref<Model> getModel(Client& client, int nextFrame, int time, const Ref<SeqType>& seq, int count, int frame);
    Ref<SoftwareModel> getInvModel(Client& client) const;  // for its picture

    // Worn by someone. The first two also start to load what is missing; the others return null when nothing shows.
    bool isHeadModelReady(Client& client, bool female) const;
    bool isWearModelReady(Client& client, bool female) const;
    Ref<RawModel> getHeadModel(Client& client, bool female) const;
    Ref<RawModel> getBodyModel(Client& client, bool female, bool isFar = false) const;

protected:
    void decodeField(int field, Buffer& buffer) override;

private:
    const Worn& wornBy(bool female) const { return female ? woman : man; }
    bool isResized() const { return resizeX != 128 || resizeY != 128 || resizeZ != 128; }
    void copyPicture(const ObjType& looks);
};

} // namespace rt4

#endif
