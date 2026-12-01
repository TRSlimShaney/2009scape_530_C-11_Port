// Phase 2 oracle: decodes every config type of a 530 cache through the real client classes
// (the *TypeList.get paths) and writes one line per id with every instance field of the type.
// tests/unit/test_config.cpp does the same with the C++ port.
//
//   java -cp build-oracle/classes tools/java-oracle/ConfigOracle.java <cache dir> <out.txt> [<dump.inc>]
//
// With a third argument it also writes the C++ field dumpers (tests/unit/gen/config_dump.inc):
// the field lists come from reflection here, so both sides always print the same fields.
// Fields are printed sorted by name; renames come from tools/java2cpp/renames.tsv.
import rt4.*;

import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.zip.CRC32;

public class ConfigOracle {
    static final class DiskProvider extends Js5ResourceProvider {
        final Cache master, cache;
        final int archive;
        Js5Index index;

        DiskProvider(Cache master, Cache cache, int archive) {
            this.master = master;
            this.cache = cache;
            this.archive = archive;
        }

        @Override
        public Js5Index fetchIndex() {
            if (index != null) return index;
            byte[] data = master.read(archive);
            if (data == null) return null;
            index = new Js5Index(data, Buffer.crc32(data, data.length));
            return index;
        }

        @Override
        public void prefetchGroup(int group) {
        }

        @Override
        public int getPercentageComplete(int group) {
            return 0;
        }

        @Override
        public byte[] fetchGroup(int group) {
            byte[] data = cache.read(group);
            if (data == null || data.length <= 2) return null;
            CRC32 crc = new CRC32();
            crc.update(data, 0, data.length - 2);
            if (index.groupChecksums[group] != (int) crc.getValue()) return null;
            int version = ((data[data.length - 2] & 0xFF) << 8) + (data[data.length - 1] & 0xFF);
            if (version != (index.groupVersions[group] & 0xFFFF)) return null;
            return data;
        }
    }

    static BufferedFile dat, idx255;
    static Cache master;

    static Js5 js5(File dir, int archive) throws IOException {
        BufferedFile idx = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx" + archive), "r", -1L), 6000, 0);
        return new Js5(new DiskProvider(master, new Cache(archive, dat, idx, 1000000), archive), false, false);
    }

    // ---- value formatting (test_config.cpp has the same rules) ----

    static void fmt(StringBuilder s, Object v, Class<?> type) {
        if (type.isPrimitive()) {
            if (type == boolean.class) s.append(((Boolean) v) ? '1' : '0');
            else if (type == char.class) s.append((int) (Character) v);
            else if (type == float.class) s.append('f').append(Float.floatToRawIntBits((Float) v));
            else if (type == double.class) s.append('d').append(Double.doubleToRawLongBits((Double) v));
            else s.append(((Number) v).longValue());
            return;
        }
        if (v == null) { s.append("null"); return; }
        if (type == JagString.class) { jag(s, (JagString) v); return; }
        if (type.isArray()) {
            Class<?> c = type.getComponentType();
            int n = Array.getLength(v);
            s.append('[');
            for (int i = 0; i < n; i++) {
                if (i > 0) s.append(',');
                fmt(s, Array.get(v, i), c);
            }
            s.append(']');
            return;
        }
        if (type == HashTable.class) {
            HashTable t = (HashTable) v;
            s.append('{');
            boolean first = true;
            for (Node n = t.head(); n != null; n = t.next()) {
                if (!first) s.append(';');
                first = false;
                s.append(n.key).append('=');
                if (n instanceof IntNode) s.append(((IntNode) n).value);
                else if (n instanceof StringNode) jag(s, ((StringNode) n).value);
                else s.append("obj");
            }
            s.append('}');
            return;
        }
        s.append("obj");
    }

    static void jag(StringBuilder s, JagString j) {
        if (j == null) { s.append("null"); return; }
        s.append('"');
        for (int i = 0; i < j.length; i++) {
            int c = j.chars[i] & 0xFF;
            if (c >= 0x20 && c < 0x7F && c != '"' && c != '\\') s.append((char) c);
            else s.append(String.format("\\x%02x", c));
        }
        s.append('"');
    }

    static List<Field> fields(Class<?> c) {
        List<Field> out = new ArrayList<>();
        for (Field f : c.getDeclaredFields())
            if (!Modifier.isStatic(f.getModifiers()) && !f.isSynthetic()) { f.setAccessible(true); out.add(f); }
        out.sort(Comparator.comparing(Field::getName));
        return out;
    }

    static String dump(Object o) throws IllegalAccessException {
        StringBuilder s = new StringBuilder();
        for (Field f : fields(o.getClass())) {
            s.append(' ').append(f.getName()).append('=');
            fmt(s, f.get(o), f.getType());
        }
        return s.toString();
    }

    // ---- the lists, in client.java order ----

    interface Getter { Object get(int id); }

    static PrintWriter out;

    static void list(String name, Getter g, List<Integer> ids) {
        out.println("# " + name + " " + ids.size());
        for (int id : ids) {
            String line;
            try {
                line = dump(g.get(id));
            } catch (Throwable t) {
                line = " ERR " + t.getClass().getSimpleName();
            }
            out.println(id + line);
        }
    }

    static List<Integer> group(Js5 a, int group) {
        List<Integer> ids = new ArrayList<>();
        for (int i = 0; i < a.getGroupCapacity(group); i++) ids.add(i);
        return ids;
    }

    // ids split as (group << shift) | file over every group of the archive
    static List<Integer> split(Js5 a, int shift) {
        List<Integer> ids = new ArrayList<>();
        for (int g = 0; g < a.capacity(); g++)
            for (int f = 0; f < a.getGroupCapacity(g); f++) ids.add((g << shift) | f);
        return ids;
    }

    public static void main(String[] args) throws Exception {
        File dir = new File(args[0]);
        dat = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.dat2"), "r", -1L), 5200, 0);
        idx255 = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx255"), "r", -1L), 6000, 0);
        master = new Cache(255, dat, idx255, 500000);
        Js5[] a = new Js5[28];
        for (int i : new int[]{0, 1, 2, 7, 8, 16, 17, 18, 19, 20, 21, 22, 24, 25}) a[i] = js5(dir, i);

        ParamTypeList.init(a[2]);
        FloTypeList.init(a[2]);
        FluTypeList.init(a[2]);
        IdkTypeList.init(a[7], a[2]);
        LocTypeList.init(a[16], a[7]);
        NpcTypeList.init(a[7], a[18]);
        ObjTypeList.init(a[19], null, a[7]);
        StructTypeList.init(a[2]);
        SeqTypeList.init(a[1], a[20], a[0]);
        BasTypeList.init(a[2]);
        SpotAnimTypeList.init(a[7], a[21]);
        VarbitTypeList.init(a[22]);
        VarpTypeList.init(a[2]);
        InvTypeList.init(a[2]);
        EnumTypeList.init(a[17]);
        QuickChatPhraseTypeList.init(a[25], a[24], new Js5QuickChatCommandDecoder());
        QuickChatCatTypeList.init(a[25], a[24]);
        LightTypeList.init(a[2]);
        CursorTypeList.init(a[2], a[8]);
        MsiTypeList.init(a[2], a[8]);

        out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(args[1]), StandardCharsets.UTF_8)));
        list("ParamType", ParamTypeList::get, group(a[2], 11));
        list("FloType", FloTypeList::get, group(a[2], 4));
        list("FluType", FluTypeList::get, group(a[2], 1));
        list("IdkType", IdkTypeList::get, group(a[2], 3));
        list("LocType", LocTypeList::get, split(a[16], 8));
        list("NpcType", NpcTypeList::get, split(a[18], 7));
        list("ObjType", ObjTypeList::get, split(a[19], 8));
        list("StructType", StructTypeList::get, group(a[2], 26));
        list("SeqType", SeqTypeList::get, split(a[20], 7));
        list("BasType", BasTypeList::get, group(a[2], 32));
        list("SpotAnimType", SpotAnimTypeList::get, split(a[21], 8));
        list("VarbitType", VarbitTypeList::get, split(a[22], 10));
        list("VarpType", VarpTypeList::get, group(a[2], 16));
        list("InvType", InvTypeList::get, group(a[2], 5));
        list("EnumType", EnumTypeList::get, split(a[17], 8));
        List<Integer> qp = group(a[24], 1);
        for (int i = 0; i < a[25].getGroupCapacity(1); i++) qp.add(0x8000 | i);
        list("QuickChatPhraseType", QuickChatPhraseTypeList::get, qp);
        List<Integer> qc = group(a[24], 0);
        for (int i = 0; i < a[25].getGroupCapacity(0); i++) qc.add(0x8000 | i);
        list("QuickChatCatType", QuickChatCatTypeList::get, qc);
        list("LightType", LightTypeList::get, group(a[2], 31));
        list("CursorType", CursorTypeList::get, group(a[2], 33));
        list("MsiType", MsiTypeList::get, group(a[2], 34));
        out.close();

        if (args.length > 2) emitCpp(Paths.get(args[2]));
    }

    // ---- C++ dumpers ----

    static void emitCpp(Path p) throws IOException {
        java.util.Map<String, String> renames = new HashMap<>();
        for (String l : Files.readAllLines(Paths.get("tools/java2cpp/renames.tsv"))) {
            String[] c = l.split("\t");
            if (c.length == 4 && c[1].equals("field")) renames.put(c[0] + "." + c[2], c[3]);
        }
        Class<?>[] cls = {ParamType.class, FloType.class, FluType.class, IdkType.class, LocType.class, NpcType.class,
                ObjType.class, StructType.class, SeqType.class, BasType.class, SpotAnimType.class, VarbitType.class,
                VarpType.class, InvType.class, EnumType.class, QuickChatPhraseType.class, QuickChatCatType.class,
                LightType.class, CursorType.class, MsiType.class};
        StringBuilder b = new StringBuilder("// Generated by tools/java-oracle/ConfigOracle.java: do not edit.\n");
        for (Class<?> c : cls) {
            String n = c.getSimpleName();
            b.append("\nstatic void dump_").append(n).append("(std::string& s, const jvm::Ref<rt4::").append(n).append(">& o) {\n");
            for (Field f : fields(c)) {
                String cpp = renames.getOrDefault(n + "." + f.getName(), f.getName());
                b.append("    s += \" ").append(f.getName()).append("=\"; fmt(s, o->").append(cpp).append(");\n");
            }
            b.append("}\n");
        }
        Files.write(p, b.toString().getBytes(StandardCharsets.UTF_8));
    }
}
