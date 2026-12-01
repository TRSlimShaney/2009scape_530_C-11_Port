// Golden data for the Phase 1 classes, produced by the real Java client classes.
// Build the oracle classes first (tools/java-oracle/build.sh), then:
//   java -cp build-oracle/classes tools/java-oracle/Phase1Oracle.java > tests/golden/phase1.txt
// tests/unit/test_phase1.cpp prints the same lines in the same order.
import rt4.*;

import java.io.ByteArrayOutputStream;
import java.util.Random;
import java.util.zip.GZIPOutputStream;

public class Phase1Oracle {
    static final StringBuilder out = new StringBuilder();
    static void p(String s) { out.append(s).append('\n'); }

    static String hex(byte[] b, int off, int len) {
        StringBuilder s = new StringBuilder();
        for (int i = off; i < off + len; i++) s.append(String.format("%02x", b[i] & 0xFF));
        return s.toString();
    }
    static String js(JagString s) { return s == null ? "null" : hex(s.chars, 0, s.length) + "/" + s.length; }
    static String err(Throwable t) { return "ERR " + t.getClass().getSimpleName(); }

    static byte[] pattern(int n) {
        byte[] b = new byte[n];
        for (int i = 0; i < n; i++) b[i] = (byte) (i * 37 + 11);
        return b;
    }

    public static void main(String[] args) throws Exception {
        buffers();
        isaac();
        strings();
        collections();
        compression();
        System.out.print(out);
    }

    static void buffers() {
        p("# buffer reads");
        byte[] data = pattern(512);
        Buffer b = new Buffer(data);
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < 4; i++) {
            s.append(' ').append(b.g1()).append(' ').append(b.g1add()).append(' ').append(b.g1neg()).append(' ').append(b.g1b())
             .append(' ').append(b.g1sub()).append(' ').append(b.g1badd()).append(' ').append(b.g1bneg()).append(' ').append(b.g1bsub())
             .append(' ').append(b.g2()).append(' ').append(b.g2add()).append(' ').append(b.g2b()).append(' ').append(b.g2badd())
             .append(' ').append(b.ig2()).append(' ').append(b.ig2b()).append(' ').append(b.ig2add()).append(' ').append(b.ig2badd())
             .append(' ').append(b.g3()).append(' ').append(b.ig3()).append(' ').append(b.g4()).append(' ').append(b.ig4())
             .append(' ').append(b.mg4()).append(' ').append(b.img4()).append(' ').append(b.g8())
             .append(' ').append(b.gsmart()).append(' ').append(b.gsmarts()).append(' ').append(b.gVarSmart())
             .append(' ').append(b.gVarLong(i + 1)).append(' ').append(b.gVarLong(8 - i));
            p("r" + i + s);
            s.setLength(0);
        }
        p("offset " + b.offset);
        b.offset = 0;
        for (int i = 0; i < 40; i++) s.append(' ').append(b.gVarInt());
        p("varint" + s);
        s.setLength(0);
        byte[] dest = new byte[16];
        b.offset = 3;
        b.gdata(16, dest);
        p("gdata " + hex(dest, 0, 16));
        b.igdata(16, dest);
        p("igdata " + hex(dest, 0, 16) + " " + b.offset);
        p("crc " + Buffer.crc32(data, 512) + " " + Buffer.crc32(7, 300, data));

        p("# buffer writes");
        Buffer w = new Buffer(600);
        int[] vals = {0, 1, -1, 127, 128, 255, 256, 32767, 32768, 65535, 65536, 0x7fffff, 0x800000, Integer.MAX_VALUE, Integer.MIN_VALUE, -123456789, 98765432};
        for (int v : vals) {
            w.p1(v); w.p1add(v); w.p1sub(v); w.p2(v); w.p2add(v); w.ip2(v); w.ip2add(v); w.p3(v);
            w.p4(v); w.ip4(v); w.mp4(v); w.imp4(v);
        }
        p("w1 " + w.offset + " " + hex(w.data, 0, w.offset));
        w.offset = 0;
        for (int v : vals) w.pVarInt(v);
        int end = w.offset;
        p("w2 " + end + " " + hex(w.data, 0, end));
        w.offset = 0;
        for (int i = 0; i < 18; i++) s.append(' ').append(w.gVarInt());
        p("w2r" + s);
        s.setLength(0);
        w.offset = 0;
        long[] lv = {0L, 1L, -1L, 0x123456789abcdefL, Long.MIN_VALUE, 255L};
        for (long v : lv) { w.p8(v); for (int sz = 1; sz <= 8; sz++) w.pVarLong(sz, v); }
        p("w3 " + w.offset + " " + hex(w.data, 0, w.offset));
        w.offset = 0;
        float[] fv = {0f, -0f, 1.5f, -2.25f, Float.NaN, Float.POSITIVE_INFINITY, 3.4028235E38f, 1.0E-40f};
        for (float f : fv) { w.pFloat(f); w.gFloat(f); }
        p("w4 " + w.offset + " " + hex(w.data, 0, w.offset));
        w.offset = 0;
        int[] sm = {0, 1, 127, 128, 255, 32767};
        for (int v : sm) w.psmarts(v);
        try { w.psmarts(32768); } catch (Throwable t) { p("psmarts " + err(t)); }
        try { w.psmarts(-1); } catch (Throwable t) { p("psmarts " + err(t)); }
        w.p1(7); w.p4(0); w.psize4(1); w.p2(9); w.psize1(2);
        p("w5 " + w.offset + " " + hex(w.data, 0, w.offset));
        int crc = w.addcrc(3);
        p("addcrc " + crc + " " + w.offset);
        try { b.gVarLong(0); } catch (Throwable t) { p("gVarLong " + err(t)); }
        try { w.pVarLong(9, 1L); } catch (Throwable t) { p("pVarLong " + err(t)); }

        p("# strings in buffers");
        Buffer sb = new Buffer(100);
        sb.pjstr(JagString.parse("hello"));
        sb.p1(0);
        sb.pjstr(JagString.parse("World 123"));
        sb.p1(0);
        sb.pjstr(JagString.parse(""));
        int len = sb.offset;
        p("pjstr " + hex(sb.data, 0, len));
        sb.offset = 0;
        p("gjstr " + js(sb.gjstr()) + " " + js(sb.gjstr2()) + " " + js(sb.gjstr()) + " " + js(sb.fastgjstr()) + " " + js(sb.fastgjstr()) + " " + sb.offset);
        sb.offset = 0;
        sb.p1(1);
        sb.offset = 0;
        try { sb.gjstr2(); } catch (Throwable t) { p("gjstr2 " + err(t)); }
        p("gjstrlen " + Buffer.gjstrlen(JagString.parse("abcd")));

        p("# xtea");
        for (int n = 0; n < 3; n++) {
            byte[] x = pattern(5 + 8 * (n + 1) + n);
            Buffer xb = new Buffer(x);
            xb.offset = 2;
            xb.tinydec(new int[]{0x12345678, -1, 0x7fffffff, n * 99991}, x.length);
            p("xtea " + n + " " + xb.offset + " " + hex(x, 0, x.length));
        }
    }

    static void isaac() {
        p("# isaac");
        GlobalConfig.USE_ISAAC = true;
        int[][] seeds = {{0, 0, 0, 0}, {1, 2, 3, 4}, {-1, 0x7fffffff, Integer.MIN_VALUE, 123456789}};
        for (int[] seed : seeds) {
            IsaacRandom r = new IsaacRandom(seed);
            StringBuilder s = new StringBuilder("isaac");
            for (int i = 0; i < 600; i++) s.append(' ').append(r.getNextKey());
            p(s.toString());
        }
        GlobalConfig.USE_ISAAC = false;
        p("isaac off " + new IsaacRandom(new int[]{1, 2, 3, 4}).getNextKey());
    }

    static final String[] STRS = {"", "a", "Hello World", "  padded  ", "UPPER lower 123", "hello. world! is this? ok",
            "some_name_here", "-42", "+17", "2147483647", "-2147483648", "2147483648", "12ab", "ff", "zz", "Zezima",
            ")3)1(U", "<col=ffffff>Text</col>", "a b c d e", "mod_ash", "x"};

    static void strings() {
        p("# jagstring");
        JagString[] all = new JagString[STRS.length + 3];
        for (int i = 0; i < STRS.length; i++) all[i] = JagString.parse(STRS[i]);
        all[STRS.length] = JagString.of("café Æther ß  nbsp ");
        all[STRS.length + 1] = JagString.of("ÀÉÖ×Þà÷ÿ Œ€");
        all[STRS.length + 2] = JagString.getNbsp();
        for (JagString s : all) {
            StringBuilder b = new StringBuilder("js " + js(s));
            b.append(" lc=").append(js(s.toLowerCase())).append(" msg=").append(js(s.encodeMessage()))
             .append(" title=").append(js(s.toTitleCase())).append(" rev=").append(js(s.reverse()))
             .append(" trim=").append(js(s.trim())).append(" slash=").append(js(s.replaceSlashWithSpace()))
             .append(" h=").append(s.getHash()).append(" lh=").append(s.longHashCode()).append(" hc=").append(s.hashCode())
             .append(" e37=").append(s.encode37()).append(" b37=").append(js(s.toBase37Name()))
             .append(" isInt=").append(s.isInt());
            try { b.append(" int=").append(s.parseInt()); } catch (Throwable t) { b.append(" int=").append(err(t)); }
            try { b.append(" hex=").append(s.parseHexString(16)); } catch (Throwable t) { b.append(" hex=").append(err(t)); }
            try { b.append(" r36=").append(s.parseHexString(36)); } catch (Throwable t) { b.append(" r36=").append(err(t)); }
            b.append(" idx=").append(s.indexOf(JagString.parse("o"))).append(',').append(s.indexOf(' ', 2))
             .append(',').append(s.indexOf(JagString.parse("ll"), 1)).append(',').append(s.indexOf(JagString.parse(""), 3));
            JagString[] parts = s.split(' ');
            b.append(" split=").append(parts.length);
            for (JagString part : parts) b.append(':').append(js(part));
            b.append(" repl=").append(js(s.replaceAll(JagString.parse("XYZ"), JagString.parse("l"))));
            if (s.length >= 2) b.append(" sub=").append(js(s.substring(1))).append(',').append(js(s.substring(s.length - 1, 1)));
            b.append(" str=").append(hex(s.toString().getBytes(java.nio.charset.StandardCharsets.UTF_8), 0, s.toString().getBytes(java.nio.charset.StandardCharsets.UTF_8).length));
            p(b.toString());
        }
        for (int i = 0; i < all.length; i++) {
            StringBuilder b = new StringBuilder("cmp " + i);
            for (int j = 0; j < all.length; j++) {
                b.append(' ').append(all[i].compare(all[j])).append('/').append(all[i].compareTo(all[j]))
                 .append('/').append(all[i].strEquals(all[j]) ? 1 : 0).append('/').append(all[i].equalsIgnoreCase(all[j]) ? 1 : 0)
                 .append('/').append(all[i].startsWith(all[j]) ? 1 : 0).append('/').append(all[i].endsWith(all[j]) ? 1 : 0)
                 .append('/').append(all[i].startsWithIgnoreCase(all[j]) ? 1 : 0);
            }
            p(b.toString());
        }
        p("intern " + (JagString.parse("Hello World") == all[2]) + " " + (JagString.parse("abc") == JagString.parse("abc")));
        int[] ints = {0, 7, -7, 10, -10, 123456789, Integer.MAX_VALUE, Integer.MIN_VALUE};
        StringBuilder b = new StringBuilder("ints");
        for (int v : ints) b.append(' ').append(js(JagString.parseInt(v))).append(',').append(js(JagString.parseIntTrue(v)));
        p(b.toString());
        b = new StringBuilder("longs");
        long[] longs = {0L, 9L, -9L, 1234567890123L, Long.MAX_VALUE, Long.MIN_VALUE};
        for (long v : longs) b.append(' ').append(js(JagString.parseLong(v)));
        p(b.toString());
        p("ip " + js(JagString.formatIp(0xC0A80001)) + " " + js(JagString.formatIp(-1)));
        JagString m = JagString.allocate(2);
        m.append('a').append('b').append('c').appendString(JagString.parse("defgh")).appendSubstring(JagString.parse("0123456789"), 2, 7);
        p("mut " + js(m) + " " + m.chars.length);
        m.setLength(20);
        p("setLength " + js(m) + " " + m.chars.length);
        p("concatChar " + js(JagString.parse("ab").concatChar(255)));
        try { JagString.parse("x").append('y'); } catch (Throwable t) { p("immutable " + err(t)); }
        try { m.append(0); } catch (Throwable t) { p("append0 " + err(t)); }
        p("concat " + js(JagString.concatenate(new JagString[]{JagString.parse("a"), null, JagString.parse("bc")})));
        p("toByteArray " + hex(JagString.parse("bytes!").toByteArray(), 0, 6));
        p("charAt " + JagString.of("ÿ").charAt(0));
        StringBuilder d = new StringBuilder("b37");
        long[] codes = {0L, 1L, 36L, 37L, 38L, 1369L, 123456789L, 6582952005840035280L, 6582952005840035281L, -5L};
        for (long c : codes) d.append(' ').append(js(Base37.decode37(c)));
        p(d.toString());
        p("decodeString " + js(JagString.decodeString(new byte[]{65, 0, 66, 67, 0, 68}, 5, 1)));
    }

    static void collections() {
        p("# collections");
        Random r = new Random(1234);
        HashTable t = new HashTable(16);
        Node[] nodes = new Node[40];
        for (int i = 0; i < nodes.length; i++) { nodes[i] = new Node(); }
        for (int step = 0; step < 400; step++) {
            int op = r.nextInt(5);
            int n = r.nextInt(nodes.length);
            long key = r.nextInt(50) - 10;
            if (op <= 1) {
                t.put(nodes[n], key);
            } else if (op == 2) {
                nodes[n].unlink();
            } else if (op == 3) {
                Node f = t.get(key);
                StringBuilder s = new StringBuilder("get " + key);
                while (f != null) { s.append(' ').append(indexOf(nodes, f)); f = t.nextWithKey(); }
                p(s.toString());
            } else {
                StringBuilder s = new StringBuilder("iter " + t.size());
                for (Node f = t.head(); f != null; f = t.next()) s.append(' ').append(indexOf(nodes, f)).append(':').append(f.key);
                HashTableIterator it = new HashTableIterator(t);
                int c = 0;
                for (Node f = it.first(); f != null; f = it.next()) c++;
                s.append(" it=").append(c);
                p(s.toString());
            }
        }
        LinkedList list = new LinkedList();
        for (int step = 0; step < 300; step++) {
            int op = r.nextInt(6);
            int n = r.nextInt(nodes.length);
            if (op == 0) list.addTail(nodes[n]);
            else if (op == 1) list.addHead(nodes[n]);
            else if (op == 2) { Node h = list.removeHead(); p("removeHead " + (h == null ? -1 : indexOf(nodes, h))); }
            else if (op == 3) nodes[n].unlink();
            else if (op == 4) {
                StringBuilder s = new StringBuilder("fwd");
                for (Node f = list.head(); f != null; f = list.next()) s.append(' ').append(indexOf(nodes, f));
                p(s.toString());
            } else {
                StringBuilder s = new StringBuilder("back");
                for (Node f = list.tail(); f != null; f = list.prev()) s.append(' ').append(indexOf(nodes, f));
                p(s.toString());
            }
        }
        list.clear();
        p("cleared " + (list.head() == null));
        LruHashTable lru = new LruHashTable(8);
        SecondaryNode[] sn = new SecondaryNode[30];
        for (int i = 0; i < sn.length; i++) sn[i] = new SecondaryNode();
        for (int step = 0; step < 300; step++) {
            int op = r.nextInt(3);
            int n = r.nextInt(sn.length);
            if (op == 0) lru.put(sn[n], n);
            else if (op == 1) { SecondaryNode g = lru.get(n); p("lru get " + n + " " + (g == null ? -1 : indexOf(sn, g))); }
            else {
                StringBuilder s = new StringBuilder("lru");
                for (Node f = lru.head(); f != null; f = lru.next()) s.append(' ').append(f.key);
                p(s.toString());
            }
        }
        SecondaryLinkedList sl = new SecondaryLinkedList();
        for (int i = 0; i < 10; i++) sl.addTail(sn[i]);
        SecondaryLinkedList.insertAfter(sn[3], sn[20]);
        StringBuilder s = new StringBuilder("slist " + sl.size());
        for (SecondaryNode f = sl.head(); f != null; f = sl.next()) s.append(' ').append(indexOf(sn, f));
        p(s.toString());
        int[] keys = new int[50];
        for (int i = 0; i < keys.length; i++) keys[i] = r.nextInt(200) - 100;
        IntHashTable iht = new IntHashTable(keys);
        s = new StringBuilder("iht");
        for (int k = -110; k <= 110; k += 3) s.append(' ').append(iht.get(k));
        p(s.toString());
    }

    static int indexOf(Object[] arr, Object o) {
        for (int i = 0; i < arr.length; i++) if (arr[i] == o) return i;
        return -2;
    }

    static void compression() throws Exception {
        p("# compression");
        byte[] raw = pattern(3000);
        for (int i = 1000; i < 2000; i++) raw[i] = (byte) (i / 100);
        ByteArrayOutputStream bos = new ByteArrayOutputStream();
        GZIPOutputStream gz = new GZIPOutputStream(bos);
        gz.write(raw);
        gz.close();
        byte[] gzBytes = bos.toByteArray();
        p("gzipdata " + hex(gzBytes, 0, gzBytes.length));  // the C++ test reads its input from here
        Buffer c = new Buffer(9 + gzBytes.length);
        c.p1(2);
        c.p4(gzBytes.length);
        c.p4(raw.length);
        c.pdata(gzBytes, gzBytes.length);
        byte[] u = Js5Compression.uncompress(c.data);
        java.util.zip.CRC32 crc = new java.util.zip.CRC32();
        crc.update(u);
        p("gzip " + u.length + " " + crc.getValue());
        Buffer s = new Buffer(5 + 50);
        s.p1(0);
        s.p4(50);
        s.pdata(raw, 50);
        p("stored " + hex(Js5Compression.uncompress(s.data), 0, 50));
        byte[] bad = c.data.clone();
        bad[9 + 10 + 3] ^= 0x55;
        bad[9 + 10 + 4] ^= 0x55;
        try { Js5Compression.uncompress(bad); p("corrupt ok"); } catch (Throwable t) { p("corrupt " + err(t) + " " + t.getMessage()); }
        bad = c.data.clone();
        bad[9] = 0;
        try { Js5Compression.uncompress(bad); } catch (Throwable t) { p("header " + err(t) + " " + t.getMessage()); }
        bad = c.data.clone();
        bad[2] = (byte) 0xff;
        try { Js5Compression.uncompress(bad); } catch (Throwable t) { p("neglen " + err(t)); }
    }
}
