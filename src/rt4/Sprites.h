// rt4/Sprites.java -> C++11. Hand-ported.
#ifndef RT4_SPRITES_H
#define RT4_SPRITES_H

#include "jvm/jvm.h"

namespace rt4 {

class IndexedSprite;
class JagString;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

class Sprites : public jvm::JObject {  // Java class
public:
    static jvm::Ref<JagString> P11_FULL;  // client!bh.s Lclient!na;
    static jvm::Ref<JagString> P12_FULL;  // client!ee.e Lclient!na;
    static jvm::Ref<JagString> B12_FULL;  // client!fm.eb Lclient!na;
    static jvm::Ref<JagString> MAPFUNCTION;  // client!bg.N Lclient!na;
    static jvm::Ref<JagString> HITMARKS;  // client!rl.S Lclient!na;
    static jvm::Ref<JagString> HITBAR_DEFAULT;  // client!vd.v Lclient!na;
    static jvm::Ref<JagString> HEADICONS_PK;  // client!jj.d Lclient!na;
    static jvm::Ref<JagString> HEADICONS_PRAYER;  // client!sh.j Lclient!na;
    static jvm::Ref<JagString> HINT_HEADICONS;  // client!hj.d Lclient!na;
    static jvm::Ref<JagString> HINT_MAPMARKERS;  // client!pe.n Lclient!na;
    static jvm::Ref<JagString> MAPFLAG;  // client!vc.ab Lclient!na;
    static jvm::Ref<JagString> CROSS;  // client!gm.db Lclient!na;
    static jvm::Ref<JagString> MAPDOTS;  // client!pe.z Lclient!na;
    static jvm::Ref<JagString> SCROLLBAR;  // client!uf.o Lclient!na;
    static jvm::Ref<JagString> NAME_ICONS;  // client!cb.eb Lclient!na;
    static jvm::Ref<JagString> FLOORSHADOWS;  // client!bh.v Lclient!na;
    static jvm::Ref<JagString> COMPASS;  // client!wl.d Lclient!na;
    static jvm::Ref<JagString> HINT_MAPEDGE;  // client!af.g Lclient!na;
    static jint p11FullId;  // client!nc.h I
    static jint p12FullId;  // client!kc.t I
    static jint b12FullId;  // client!fm.V I
    static jint mapfunctionId;  // client!wl.A I
    static jint hitmarksId;  // client!kd.Cb I
    static jint hitbarId;  // client!client.W I
    static jint headiconsPkId;  // client!rg.C I
    static jint headiconsPrayerId;  // client!ck.F I
    static jint hintHeadId;  // client!qg.R I
    static jint hintMapMarkId;  // client!lj.s I
    static jint mapflagId;  // client!bi.fb I
    static jint crossId;  // client!ci.t I
    static jint mapdotsId;  // client!gd.l I
    static jint scrollbarId;  // client!jk.J I
    static jint nameIconsId;  // client!sd.I I
    static jint floorShadowsId;  // client!gk.j I
    static jint compassId;  // client!n.b I
    static jint hintMapEdgeId;  // client!ka.u I
    static jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > floorShadows;  // client!tj.d [Lclient!ek;
    static jvm::JArray<jvm::Ref<SoftwareSprite> > mapfunctions;  // client!nk.L [Lclient!mm;
    static jvm::JArray<jvm::Ref<Sprite> > hitmarks;  // client!re.w [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > hitbars;  // client!jb.k [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > headiconPks;  // client!rl.V [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > headiconPrayers;  // client!km.sc [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > headhints;  // client!wh.l [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > mapmarkhints;  // client!lj.t [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > crosses;  // client!tg.d [Lclient!qf;
    static jvm::Ref<Sprite> mapflags;  // client!gk.l Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > mapdots;  // client!l.j [Lclient!qf;
    static jvm::JArray<jvm::Ref<IndexedSprite> > nameIcons;  // client!mi.T [Lclient!ok;
    static jvm::JArray<jvm::Ref<IndexedSprite> > scrollbars;  // client!th.f [Lclient!ok;
    static jvm::Ref<Sprite> compass;  // client!ic.a Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > hintMapEdge;  // client!wi.R [Lclient!qf;
    static jvm::JArray<jvm::Ref<Sprite> > mapfuncs;  // client!fe.lc [Lclient!qf;

    Sprites();
    virtual ~Sprites();

    static void init(jvm::Ref<Js5> archive);  // client!g.a (ILclient!ve;)V
    static jint getReady(jvm::Ref<Js5> archive);  // client!cd.a (Lclient!ve;B)I
    static void load(jvm::Ref<Js5> archive);  // client!cg.a (ILclient!ve;)V
    static jint total();  // client!f.h (I)I
    static void clear();  // client!ja.a (Z)V

    static void clinit();
};

} // namespace rt4

#endif
