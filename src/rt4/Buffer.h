// rt4/Buffer.java -> C++11. Hand-ported.
#ifndef RT4_BUFFER_H
#define RT4_BUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/Node.h"

namespace rt4 {

class JagString;

// client!wa
class Buffer : public Node {  // Java class
public:
    static jvm::JArray<jvm::JArray<jbyte> > allocatedMin;  // client!wi.X [[B
    static jvm::JArray<jvm::JArray<jbyte> > allocatedMid;  // client!bb.t [[B
    static jvm::JArray<jvm::JArray<jbyte> > allocatedMax;  // client!dc.db [[B
    static jvm::JArray<jint> CRC32_TABLE;  // client!fi.c [I
    static jvm::JArray<jlong> CRC64_TABLE;  // client!qj.a [J
    static jint allocatedMinCount;  // client!ja.j I
    static jint allocatedMidCount;  // client!ug.r I
    static jint allocatedMaxCount;  // client!sd.T I
    jvm::JArray<jbyte> data;  // client!wa.y [B
    jint offset{};  // client!wa.T I

    explicit Buffer(jint size);  // client!wa.<init> (I)V
    explicit Buffer(jvm::JArray<jbyte> src);  // client!wa.<init> ([B)V
    virtual ~Buffer();

    static jvm::JArray<jbyte> allocate(jint length);  // client!sh.a (II)[B; synchronized
    static jint crc32(jint offset, jint size, jvm::JArray<jbyte> src);  // client!nf.a (II[BB)I
    static jint crc32(jvm::JArray<jbyte> src, jint size);  // client!fk.a ([BIZ)I
    jint addcrc(jint off);  // client!wa.c (BI)I
    void tinydec(jvm::JArray<jint> key, jint len);  // client!wa.a ([IIII)V
    void rsaenc(jvm::Ref<jext::java_math_BigInteger> exp, jvm::Ref<jext::java_math_BigInteger> mod);  // client!wa.a (Ljava/math/BigInteger;Ljava/math/BigInteger;I)V
    jint g1();  // client!wa.p (B)I
    jint g1add();  // client!wa.g (B)I
    jint g1neg();  // client!wa.g (Z)I
    jbyte g1b();  // client!wa.d (Z)B
    jint g1sub();  // client!wa.c (Z)I
    jbyte g1badd();  // client!wa.n (I)B
    jbyte g1bneg();  // client!wa.i (B)B
    jbyte g1bsub();  // client!wa.b (Z)B
    jint g2();  // client!wa.c (I)I
    jint g2add();  // client!wa.g (I)I
    jint g2b();  // client!wa.l (B)I
    jint g2badd();  // client!wa.d (I)I
    jint ig2();  // client!wa.i (I)I
    jint ig2b();  // client!wa.m (B)I
    jint ig2add();  // client!wa.k (B)I
    jint ig2badd();  // client!wa.m (I)I
    jint g3();  // client!wa.n (B)I
    jint ig3();  // client!wa.h (B)I
    jint g4();  // client!wa.e (I)I
    jint ig4();  // client!wa.l (I)I
    jint mg4();  // client!wa.o (B)I
    jint img4();  // client!wa.k (I)I
    void gFloat(jfloat value);  // client!wa.a (FB)V
    jlong g8();  // client!wa.f (I)J
    jint gsmart();  // client!wa.p (I)I
    jint gsmarts();  // client!wa.f (Z)I
    jint gVarSmart();  // client!wa.j (B)I
    jint gVarInt();  // client!wa.d (B)I
    jlong gVarLong(jint len);  // client!wa.i (II)J
    void gdata(jint len, jvm::JArray<jbyte> dest);  // client!wa.a (II[BB)V
    void igdata(jint offset, jvm::JArray<jbyte> dest);  // client!wa.a (II[BI)V
    jvm::Ref<JagString> gjstr();  // client!wa.e (Z)Lclient!na;
    jvm::Ref<JagString> gjstr2();  // client!wa.h (I)Lclient!na;
    jvm::Ref<JagString> fastgjstr();  // client!wa.f (B)Lclient!na;
    static jint gjstrlen(jvm::Ref<JagString> str);  // client!si.a (BLclient!na;)I
    void p1(jint value);  // client!wa.a (BI)V
    void p1add(jint value);  // client!wa.m (II)V
    void p1sub(jint value);  // client!wa.d (II)V
    void psize1(jint length);  // client!wa.b (BI)V
    void p2(jint value);  // client!wa.o (II)V
    void p2add(jint value);  // client!wa.l (II)V
    void ip2(jint value);  // client!wa.n (II)V
    void ip2add(jint value);  // client!wa.a (IB)V
    void p3(jint value);  // client!wa.k (II)V
    void p4(jint value);  // client!wa.b (II)V
    void ip4(jint value);  // client!wa.e (II)V
    void mp4(jint value);  // client!wa.f (II)V
    void imp4(jint value);  // client!wa.j (II)V
    void psize4(jint len);  // client!wa.c (II)V
    void pFloat(jfloat value);  // client!wa.a (IF)V
    void p8(jlong value);  // client!wa.a (JI)V
    void pVarInt(jint value);  // client!wa.h (II)V
    void pVarLong(jint size, jlong value);  // client!wa.a (IIJ)V
    void pjstr(jvm::Ref<JagString> value);  // client!wa.a (ILclient!na;)V
    void pdata(jvm::JArray<jbyte> src, jint len);  // client!wa.a ([BIII)V
    void psmarts(jint value);  // client!wa.g (II)V

    static void clinit();
    static jvm::Monitor classMonitor;  // static synchronized methods
};

} // namespace rt4

#endif
