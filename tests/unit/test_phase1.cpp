// Differential test of the Phase 1 classes against tests/golden/phase1.txt
// (produced by tools/java-oracle/Phase1Oracle.java). Mirrors that program line for line.
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "jvm/jvm.h"
#include "cache/Bzip2Decompressor.h"
#include "cache/Cache.h"
#include "cache/Js5Compression.h"
#include "config/GlobalConfig.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/HashTableIterator.h"
#include "core/IntHashTable.h"
#include "core/IsaacRandom.h"
#include "core/JagString.h"
#include "core/LinkedList.h"
#include "core/LruHashTable.h"
#include "core/Node.h"
#include "core/SecondaryLinkedList.h"
#include "core/SecondaryNode.h"
#include "../support/JavaText.h"

using namespace rt4;
using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace rt4 { void clinitAll(); }

static std::ostringstream out;
static void p(const std::string& s) { out << s << '\n'; }
static std::string S(int64_t v) { return std::to_string((long long)v); }
static std::string B(bool v) { return v ? "true" : "false"; }

static std::string hex(const JArray<int8_t>& b, int off, int len) {
    std::string s;
    char buf[3];
    for (int i = off; i < off + len; i++) {
        std::snprintf(buf, sizeof buf, "%02x", b[i] & 0xFF);
        s += buf;
    }
    return s;
}
static std::string hexs(const std::string& b) {
    std::string s;
    char buf[3];
    for (size_t i = 0; i < b.size(); i++) {
        std::snprintf(buf, sizeof buf, "%02x", (unsigned char)b[i]);
        s += buf;
    }
    return s;
}
static std::string js(const Ref<JagString>& s) { return s == nullptr ? "null" : hex(s->chars, 0, s->length_) + "/" + S(s->length_); }
static std::string err(const jvm::Throwable& t) { return std::string("ERR ") + t.getClassName(); }
static Ref<JagString> P(const char* s) { return javaText(s); }

static JArray<int8_t> pattern(int n) {
    JArray<int8_t> b(n);
    for (int i = 0; i < n; i++) b[i] = jvm::i2b(i * 37 + 11);
    return b;
}

static void buffers() {
    p("# buffer reads");
    JArray<int8_t> data = pattern(512);
    Ref<Buffer> b = jnew<Buffer>(data);
    std::string s;
    for (int i = 0; i < 4; i++) {
        // one value per statement: Java evaluates left to right, C++ would not
        s += " " + S(b->g1()); s += " " + S(b->g1add()); s += " " + S(b->g1neg()); s += " " + S(b->g1b());
        s += " " + S(b->g1sub()); s += " " + S(b->g1badd()); s += " " + S(b->g1bneg()); s += " " + S(b->g1bsub());
        s += " " + S(b->g2()); s += " " + S(b->g2add()); s += " " + S(b->g2b()); s += " " + S(b->g2badd());
        s += " " + S(b->ig2()); s += " " + S(b->ig2b()); s += " " + S(b->ig2add()); s += " " + S(b->ig2badd());
        s += " " + S(b->g3()); s += " " + S(b->ig3()); s += " " + S(b->g4()); s += " " + S(b->ig4());
        s += " " + S(b->mg4()); s += " " + S(b->img4()); s += " " + S(b->g8());
        s += " " + S(b->gsmart()); s += " " + S(b->gsmarts()); s += " " + S(b->gVarSmart());
        s += " " + S(b->gVarLong(i + 1)); s += " " + S(b->gVarLong(8 - i));
        p("r" + S(i) + s);
        s.clear();
    }
    p("offset " + S(b->offset));
    b->offset = 0;
    for (int i = 0; i < 40; i++) s += " " + S(b->gVarInt());
    p("varint" + s);
    s.clear();
    JArray<int8_t> dest(16);
    b->offset = 3;
    b->gdata(16, dest);
    p("gdata " + hex(dest, 0, 16));
    b->igdata(16, dest);
    p("igdata " + hex(dest, 0, 16) + " " + S(b->offset));
    p("crc " + S(Buffer::crc32(data, 512)) + " " + S(Buffer::crc32(7, 300, data)));

    p("# buffer writes");
    Ref<Buffer> w = jnew<Buffer>(600);
    const int vals[] = {0, 1, -1, 127, 128, 255, 256, 32767, 32768, 65535, 65536, 0x7fffff, 0x800000, INT32_MAX, INT32_MIN, -123456789, 98765432};
    for (int v : vals) {
        w->p1(v); w->p1add(v); w->p1sub(v); w->p2(v); w->p2add(v); w->ip2(v); w->ip2add(v); w->p3(v);
        w->p4(v); w->ip4(v); w->mp4(v); w->imp4(v);
    }
    p("w1 " + S(w->offset) + " " + hex(w->data, 0, w->offset));
    w->offset = 0;
    for (int v : vals) w->pVarInt(v);
    int end = w->offset;
    p("w2 " + S(end) + " " + hex(w->data, 0, end));
    w->offset = 0;
    for (int i = 0; i < 18; i++) s += " " + S(w->gVarInt());
    p("w2r" + s);
    s.clear();
    w->offset = 0;
    const int64_t lv[] = {0LL, 1LL, -1LL, 0x123456789abcdefLL, INT64_MIN, 255LL};
    for (int64_t v : lv) { w->p8(v); for (int sz = 1; sz <= 8; sz++) w->pVarLong(sz, v); }
    p("w3 " + S(w->offset) + " " + hex(w->data, 0, w->offset));
    w->offset = 0;
    const float fv[] = {0.0f, -0.0f, 1.5f, -2.25f, jvm::intBitsToFloat(0x7fc00000), std::numeric_limits<float>::infinity(), 3.4028235E38f, 1.0E-40f};
    for (float f : fv) { w->pFloat(f); w->gFloat(f); }
    p("w4 " + S(w->offset) + " " + hex(w->data, 0, w->offset));
    w->offset = 0;
    const int sm[] = {0, 1, 127, 128, 255, 32767};
    for (int v : sm) w->psmarts(v);
    try { w->psmarts(32768); } catch (const jvm::Throwable& t) { p("psmarts " + err(t)); }
    try { w->psmarts(-1); } catch (const jvm::Throwable& t) { p("psmarts " + err(t)); }
    w->p1(7); w->p4(0); w->psize4(1); w->p2(9); w->psize1(2);
    p("w5 " + S(w->offset) + " " + hex(w->data, 0, w->offset));
    int crc = w->addcrc(3);
    p("addcrc " + S(crc) + " " + S(w->offset));
    try { b->gVarLong(0); } catch (const jvm::Throwable& t) { p("gVarLong " + err(t)); }
    try { w->pVarLong(9, 1LL); } catch (const jvm::Throwable& t) { p("pVarLong " + err(t)); }

    p("# strings in buffers");
    Ref<Buffer> sb = jnew<Buffer>(100);
    sb->pjstr(P("hello"));
    sb->p1(0);
    sb->pjstr(P("World 123"));
    sb->p1(0);
    sb->pjstr(P(""));
    int len = sb->offset;
    p("pjstr " + hex(sb->data, 0, len));
    sb->offset = 0;
    {
        std::string a1 = js(sb->gjstr());
        std::string a2 = js(sb->gjstr2());
        std::string a3 = js(sb->gjstr());
        std::string a4 = js(sb->fastgjstr());
        std::string a5 = js(sb->fastgjstr());
        p("gjstr " + a1 + " " + a2 + " " + a3 + " " + a4 + " " + a5 + " " + S(sb->offset));
    }
    sb->offset = 0;
    sb->p1(1);
    sb->offset = 0;
    try { sb->gjstr2(); } catch (const jvm::Throwable& t) { p("gjstr2 " + err(t)); }
    p("gjstrlen " + S(Buffer::gjstrlen(P("abcd"))));

    p("# xtea");
    for (int n = 0; n < 3; n++) {
        JArray<int8_t> x = pattern(5 + 8 * (n + 1) + n);
        Ref<Buffer> xb = jnew<Buffer>(x);
        xb->offset = 2;
        xb->tinydec(JArray<int>{0x12345678, -1, 0x7fffffff, n * 99991}, x.length());
        p("xtea " + S(n) + " " + S(xb->offset) + " " + hex(x, 0, x.length()));
    }
}

static void isaac() {
    p("# isaac");
    GlobalConfig::USE_ISAAC = true;
    const int seeds[3][4] = {{0, 0, 0, 0}, {1, 2, 3, 4}, {-1, 0x7fffffff, INT32_MIN, 123456789}};
    for (int k = 0; k < 3; k++) {
        Ref<IsaacRandom> r = jnew<IsaacRandom>(JArray<int>{seeds[k][0], seeds[k][1], seeds[k][2], seeds[k][3]});
        std::string s = "isaac";
        for (int i = 0; i < 600; i++) s += " " + S(r->getNextKey());
        p(s);
    }
    GlobalConfig::USE_ISAAC = false;
    p("isaac off " + S(jnew<IsaacRandom>(JArray<int>{1, 2, 3, 4})->getNextKey()));
}

static const char* STRS[] = {"", "a", "Hello World", "  padded  ", "UPPER lower 123", "hello. world! is this? ok",
                             "some_name_here", "-42", "+17", "2147483647", "-2147483648", "2147483648", "12ab", "ff", "zz", "Zezima",
                             ")3)1(U", "<col=ffffff>Text</col>", "a b c d e", "mod_ash", "x"};

static void strings() {
    p("# jagstring");
    const int n = sizeof(STRS) / sizeof(STRS[0]);
    std::vector<Ref<JagString> > all;
    for (int i = 0; i < n; i++) all.push_back(P(STRS[i]));
    all.push_back(JagString::of(u8"café Æther ß  nbsp "));
    all.push_back(JagString::of(u8"ÀÉÖ×Þà÷ÿ Œ€"));
    all.push_back(JagString::getNbsp());
    for (size_t k = 0; k < all.size(); k++) {
        Ref<JagString> s = all[k];
        std::string b = "js " + js(s);
        b += " lc=" + js(s->toLowerCase()) + " msg=" + js(s->encodeMessage());
        b += " title=" + js(s->toTitleCase()) + " rev=" + js(s->reverse());
        b += " trim=" + js(s->trim()) + " slash=" + js(s->replaceSlashWithSpace());
        b += " h=" + S(s->getHash()) + " lh=" + S(s->longHashCode()) + " hc=" + S(s->hashCode());
        b += " e37=" + S(s->encode37()) + " b37=" + js(s->toBase37Name());
        b += " isInt=" + B(s->isInt());
        // as in Java's StringBuilder chain, " int=" is appended before parseInt() can throw
        try { b += " int="; b += S(s->parseInt()); } catch (const jvm::Throwable& t) { b += " int=" + err(t); }
        try { b += " hex="; b += S(s->parseHexString(16)); } catch (const jvm::Throwable& t) { b += " hex=" + err(t); }
        try { b += " r36="; b += S(s->parseHexString(36)); } catch (const jvm::Throwable& t) { b += " r36=" + err(t); }
        b += " idx=" + S(s->indexOf(P("o"))) + "," + S(s->indexOf(' ', 2));
        b += "," + S(s->indexOf(P("ll"), 1)) + "," + S(s->indexOf(P(""), 3));
        JArray<Ref<JagString> > parts = s->split(' ');
        b += " split=" + S(parts.length());
        for (int i = 0; i < parts.length(); i++) b += ":" + js(parts[i]);
        b += " repl=" + js(s->replaceAll(P("XYZ"), P("l")));
        if (s->length_ >= 2) {
            std::string s1 = js(s->substring(1));
            b += " sub=" + s1 + "," + js(s->substring(s->length_ - 1, 1));
        }
        b += " str=" + hexs(s->toString());
        p(b);
    }
    for (size_t i = 0; i < all.size(); i++) {
        std::string b = "cmp " + S((int64_t)i);
        for (size_t j = 0; j < all.size(); j++) {
            b += " " + S(all[i]->compare(all[j])) + "/" + S(all[i]->compareTo(all[j]));
            b += "/" + S(all[i]->strEquals(all[j]) ? 1 : 0) + "/" + S(all[i]->equalsIgnoreCase(all[j]) ? 1 : 0);
            b += "/" + S(all[i]->startsWith(all[j]) ? 1 : 0) + "/" + S(all[i]->endsWith(all[j]) ? 1 : 0);
            b += "/" + S(all[i]->startsWithIgnoreCase(all[j]) ? 1 : 0);
        }
        p(b);
    }
    {
        bool a = P("Hello World") == all[2];
        bool c = P("abc") == P("abc");
        p("intern " + B(a) + " " + B(c));
    }
    const int ints[] = {0, 7, -7, 10, -10, 123456789, INT32_MAX, INT32_MIN};
    std::string b = "ints";
    for (int v : ints) b += " " + js(JagString::parseInt(v)) + "," + js(JagString::parseIntTrue(v));
    p(b);
    b = "longs";
    const int64_t longs[] = {0LL, 9LL, -9LL, 1234567890123LL, INT64_MAX, INT64_MIN};
    for (int64_t v : longs) b += " " + js(JagString::parseLong(v));
    p(b);
    p("ip " + js(JagString::formatIp((int)0xC0A80001)) + " " + js(JagString::formatIp(-1)));
    Ref<JagString> m = JagString::allocate(2);
    m->append('a')->append('b')->append('c')->appendString(P("defgh"))->appendSubstring(P("0123456789"), 2, 7);
    p("mut " + js(m) + " " + S(m->chars.length()));
    m->setLength(20);
    p("setLength " + js(m) + " " + S(m->chars.length()));
    p("concatChar " + js(P("ab")->concatChar(255)));
    try { P("x")->append('y'); } catch (const jvm::Throwable& t) { p("immutable " + err(t)); }
    try { m->append(0); } catch (const jvm::Throwable& t) { p("append0 " + err(t)); }
    p("concat " + js(JagString::concatenate(JArray<Ref<JagString> >{P("a"), nullptr, P("bc")})));
    p("toByteArray " + hex(P("bytes!")->toByteArray(), 0, 6));
    p("charAt " + S(JagString::of(u8"ÿ")->charAt(0)));
    std::string d = "b37";
    const int64_t codes[] = {0LL, 1LL, 36LL, 37LL, 38LL, 1369LL, 123456789LL, 6582952005840035280LL, 6582952005840035281LL, -5LL};
    for (int64_t c : codes) d += " " + js(Base37::decode37(c));
    p(d);
    p("decodeString " + js(JagString::decodeString(JArray<int8_t>{65, 0, 66, 67, 0, 68}, 5, 1)));
}

template <typename T>
static int indexOf(const std::vector<Ref<T> >& arr, const Ref<Node>& o) {
    for (size_t i = 0; i < arr.size(); i++) if (arr[i].get() == o.get()) return (int)i;
    return -2;
}

static void collections() {
    p("# collections");
    jvm::JRandom r(1234);
    Ref<HashTable<Node>> t = jnew<HashTable<Node>>(16);
    std::vector<Ref<Node> > nodes;
    for (int i = 0; i < 40; i++) nodes.push_back(jnew<Node>());
    for (int step = 0; step < 400; step++) {
        int op = r.nextInt(5);
        int n = r.nextInt((int)nodes.size());
        int64_t key = r.nextInt(50) - 10;
        if (op <= 1) {
            t->put(nodes[n], key);
        } else if (op == 2) {
            nodes[n]->unlink();
        } else if (op == 3) {
            Ref<Node> f = t->get(key);
            std::string s = "get " + S(key);
            while (f != nullptr) { s += " " + S(indexOf(nodes, f)); f = t->nextWithKey(); }
            p(s);
        } else {
            std::string s = "iter " + S(t->size());
            for (Ref<Node> f = t->head(); f != nullptr; f = t->next()) s += " " + S(indexOf(nodes, f)) + ":" + S(f->key);
            Ref<HashTableIterator<Node>> it = jnew<HashTableIterator<Node>>(t);
            int c = 0;
            for (Ref<Node> f = it->first(); f != nullptr; f = it->next()) c++;
            s += " it=" + S(c);
            p(s);
        }
    }
    Ref<LinkedList<Node>> list = jnew<LinkedList<Node>>();
    for (int step = 0; step < 300; step++) {
        int op = r.nextInt(6);
        int n = r.nextInt((int)nodes.size());
        if (op == 0) list->addTail(nodes[n]);
        else if (op == 1) list->addHead(nodes[n]);
        else if (op == 2) { Ref<Node> h = list->removeHead(); p("removeHead " + S(h == nullptr ? -1 : indexOf(nodes, h))); }
        else if (op == 3) nodes[n]->unlink();
        else if (op == 4) {
            std::string s = "fwd";
            for (Ref<Node> f = list->head(); f != nullptr; f = list->next()) s += " " + S(indexOf(nodes, f));
            p(s);
        } else {
            std::string s = "back";
            for (Ref<Node> f = list->tail(); f != nullptr; f = list->prev()) s += " " + S(indexOf(nodes, f));
            p(s);
        }
    }
    list->clear();
    p("cleared " + B(list->head() == nullptr));
    Ref<LruHashTable<SecondaryNode>> lru = jnew<LruHashTable<SecondaryNode>>(8);
    std::vector<Ref<SecondaryNode> > sn;
    for (int i = 0; i < 30; i++) sn.push_back(jnew<SecondaryNode>());
    for (int step = 0; step < 300; step++) {
        int op = r.nextInt(3);
        int n = r.nextInt((int)sn.size());
        if (op == 0) lru->put(sn[n], n);
        else if (op == 1) { Ref<SecondaryNode> g = lru->get(n); p("lru get " + S(n) + " " + S(g == nullptr ? -1 : indexOf(sn, g))); }
        else {
            std::string s = "lru";
            for (Ref<Node> f = lru->head(); f != nullptr; f = lru->next()) s += " " + S(f->key);
            p(s);
        }
    }
    Ref<SecondaryLinkedList<SecondaryNode>> sl = jnew<SecondaryLinkedList<SecondaryNode>>();
    for (int i = 0; i < 10; i++) sl->addTail(sn[i]);
    SecondaryNodeList::insertAfter(sn[3], sn[20]);
    std::string s = "slist " + S(sl->size());
    for (Ref<SecondaryNode> f = sl->head(); f != nullptr; f = sl->next()) s += " " + S(indexOf(sn, f));
    p(s);
    JArray<int> keys(50);
    for (int i = 0; i < keys.length(); i++) keys[i] = r.nextInt(200) - 100;
    Ref<IntHashTable> iht = jnew<IntHashTable>(keys);
    s = "iht";
    for (int k = -110; k <= 110; k += 3) s += " " + S(iht->get(k));
    p(s);
}

static JArray<int8_t> fromHex(const std::string& h) {
    JArray<int8_t> b((int)(h.size() / 2));
    for (int i = 0; i < b.length(); i++) b[i] = (int8_t)std::stoi(h.substr((size_t)i * 2, 2), 0, 16);
    return b;
}

static void compression(const std::string& gzipHex) {
    p("# compression");
    JArray<int8_t> raw = pattern(3000);
    for (int i = 1000; i < 2000; i++) raw[i] = jvm::i2b(i / 100);
    JArray<int8_t> gzBytes = fromHex(gzipHex);
    p("gzipdata " + hex(gzBytes, 0, gzBytes.length()));
    Ref<Buffer> c = jnew<Buffer>(9 + gzBytes.length());
    c->p1(2);
    c->p4(gzBytes.length());
    c->p4(raw.length());
    c->pdata(gzBytes, gzBytes.length());
    JArray<int8_t> u = Js5Compression::uncompress(c->data);
    // java.util.zip.CRC32 value: unsigned
    p("gzip " + S(u.length()) + " " + S((int64_t)(uint32_t)Buffer::crc32(u, u.length())));
    Ref<Buffer> s = jnew<Buffer>(5 + 50);
    s->p1(0);
    s->p4(50);
    s->pdata(raw, 50);
    p("stored " + hex(Js5Compression::uncompress(s->data), 0, 50));
    JArray<int8_t> bad = c->data.clone();
    bad[9 + 10 + 3] ^= 0x55;
    bad[9 + 10 + 4] ^= 0x55;
    try { Js5Compression::uncompress(bad); p("corrupt ok"); } catch (const jvm::Throwable& t) { p("corrupt " + err(t) + " " + (t.hasMessage() ? t.getMessage() : "null")); }
    bad = c->data.clone();
    bad[9] = 0;
    try { Js5Compression::uncompress(bad); } catch (const jvm::Throwable& t) { p("header " + err(t) + " " + (t.hasMessage() ? t.getMessage() : "null")); }
    bad = c->data.clone();
    bad[2] = (int8_t)0xff;
    try { Js5Compression::uncompress(bad); } catch (const jvm::Throwable& t) { p("neglen " + err(t)); }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <golden/phase1.txt>\n", argv[0]);
        return 2;
    }
    std::ifstream f(argv[1], std::ios::binary);
    if (!f) { std::fprintf(stderr, "cannot open %s\n", argv[1]); return 2; }
    std::string expected((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::string gzipHex;
    {
        size_t at = expected.find("\ngzipdata ");
        if (at == std::string::npos) { std::fprintf(stderr, "golden has no gzipdata line\n"); return 2; }
        size_t start = at + 10, stop = expected.find('\n', start);
        gzipHex = expected.substr(start, stop - start);
        if (!gzipHex.empty() && gzipHex[gzipHex.size() - 1] == '\r') gzipHex.erase(gzipHex.size() - 1);
    }

    // The Phase 1 classes' static initializers (the rest of clinitAll is not ported yet).
    Buffer::clinit();
    JagString::clinit();
    Base37::clinit();
    Js5Compression::clinit();
    Bzip2Decompressor::clinit();
    Cache::clinit();

    try {
        buffers();
        isaac();
        strings();
        collections();
        compression(gzipHex);
    } catch (const jvm::Throwable& t) {
        std::fprintf(stderr, "uncaught %s\n", t.what());
        return 1;
    }

    std::string actual = out.str();
    std::istringstream es(expected), as(actual);
    std::string el, al;
    int line = 0, mismatches = 0;
    while (true) {
        bool eo = (bool)std::getline(es, el), ao = (bool)std::getline(as, al);
        if (!eo && !ao) break;
        ++line;
        if (!el.empty() && el[el.size() - 1] == '\r') el.erase(el.size() - 1);
        if (el != al) {
            if (++mismatches <= 8) {
                std::fprintf(stderr, "line %d\n  java: %.300s\n  c++ : %.300s\n", line, el.c_str(), al.c_str());
            }
        }
    }
    std::printf("phase1: %d golden lines, %d mismatches\n", line, mismatches);
    return mismatches ? 1 : 0;
}
