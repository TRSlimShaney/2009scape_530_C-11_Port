#ifndef RT4_BUFFER_H
#define RT4_BUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/Node.h"

namespace rt4 {

class JagString;

class Buffer : public Node {
public:
    static JArray<JArray<int8_t>> allocatedMin;
    static JArray<JArray<int8_t>> allocatedMid;
    static JArray<JArray<int8_t>> allocatedMax;
    static JArray<int> CRC32_TABLE;
    static JArray<int64_t> CRC64_TABLE;
    static int allocatedMinCount;
    static int allocatedMidCount;
    static int allocatedMaxCount;
    JArray<int8_t> data;
    int offset{};

    explicit Buffer(int size);
    explicit Buffer(JArray<int8_t> src);
    virtual ~Buffer();

    static JArray<int8_t> allocate(int length);  // (II)[B; synchronized
    static int crc32(int offset, int size, JArray<int8_t> src);
    static int crc32(JArray<int8_t> src, int size);
    int addcrc(int off);
    void tinydec(JArray<int> key, int len);
    void rsaenc(Ref<jext::java_math_BigInteger> exp, Ref<jext::java_math_BigInteger> mod);
    int g1();
    int g1add();
    int g1neg();
    int8_t g1b();
    int g1sub();
    int8_t g1badd();
    int8_t g1bneg();
    int8_t g1bsub();
    int g2();
    int g2add();
    int g2b();
    int g2badd();
    int ig2();
    int ig2b();
    int ig2add();
    int ig2badd();
    int g3();
    int ig3();
    int g4();
    int ig4();
    int mg4();
    int img4();
    void gFloat(float value);
    int64_t g8();
    int gsmart();
    int gsmarts();
    int gVarSmart();
    int gVarInt();
    int64_t gVarLong(int len);
    void gdata(int len, JArray<int8_t> dest);
    void igdata(int offset, JArray<int8_t> dest);
    Ref<JagString> gjstr();
    Ref<JagString> gjstr2();
    Ref<JagString> fastgjstr();
    static int gjstrlen(Ref<JagString> str);
    void p1(int value);
    void p1add(int value);
    void p1sub(int value);
    void psize1(int length);
    void p2(int value);
    void p2add(int value);
    void ip2(int value);
    void ip2add(int value);
    void p3(int value);
    void p4(int value);
    void ip4(int value);
    void mp4(int value);
    void imp4(int value);
    void psize4(int len);
    void pFloat(float value);
    void p8(int64_t value);
    void pVarInt(int value);
    void pVarLong(int size, int64_t value);
    void pjstr(Ref<JagString> value);
    void pdata(JArray<int8_t> src, int len);
    void psmarts(int value);

    static void clinit();
    static jvm::Monitor classMonitor;  // static synchronized methods
};

} // namespace rt4

#endif
