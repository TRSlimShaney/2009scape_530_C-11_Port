// Phase 2 oracle for decoded assets: every model (RawModel), every animation frameset
// (AnimFrameset/AnimFrame/AnimBase), every sprite group as software sprites and as indexed
// sprites, every texture (normal and low detail) and text drawn with the game's fonts into a
// software raster. Primitive arrays are printed as a length and an FNV-1a hash.
// tests/unit/test_assets.cpp does the same with the C++ port.
//
//   java -cp build-oracle/classes tools/java-oracle/AssetOracle.java <cache dir> <out.txt> [<gen dir>]
//
// With a third argument it also writes the C++ field dumpers (asset_dump_decl.inc, asset_dump.inc).
import rt4.*;

import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.zip.CRC32;

public class AssetOracle {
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

    static BufferedFile dat;
    static Cache master;

    static Js5 js5(File dir, int archive) throws IOException {
        BufferedFile idx = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx" + archive), "r", -1L), 6000, 0);
        return new Js5(new DiskProvider(master, new Cache(archive, dat, idx, 1000000), archive), false, false);
    }

    // classes dumped field by field (as {...}) wherever they appear
    static final Class<?>[] DUMPED = {RawModel.class, AnimFrameset.class, AnimFrame.class, AnimBase.class,
            SoftwareSprite.class, SoftwareIndexedSprite.class};
    static final Set<Class<?>> DUMPED_SET = new HashSet<>(Arrays.asList(DUMPED));
    // shared by many owners: printed as a hash of their dump ({h:...}) to keep the output small
    static final Set<Class<?>> HASHED_SET = new HashSet<>(Arrays.asList(AnimBase.class));

    static long fnvString(String str) {
        long h = FNV0;
        for (byte b : str.getBytes(StandardCharsets.UTF_8)) {
            h ^= b & 0xFF;
            h *= 0x100000001b3L;
        }
        return h;
    }

    // ---- value formatting (test_assets.cpp has the same rules) ----

    static long fnv(long h, long v) {
        for (int i = 0; i < 8; i++) {
            h ^= (v >>> (8 * i)) & 0xFF;
            h *= 0x100000001b3L;
        }
        return h;
    }

    static final long FNV0 = 0xcbf29ce484222325L;

    static long elem(Object a, int i, Class<?> c) {
        if (c == boolean.class) return Array.getBoolean(a, i) ? 1 : 0;
        if (c == char.class) return Array.getChar(a, i);
        if (c == float.class) return Float.floatToRawIntBits(Array.getFloat(a, i));
        if (c == double.class) return Double.doubleToRawLongBits(Array.getDouble(a, i));
        return ((Number) Array.get(a, i)).longValue();
    }

    static void fmt(StringBuilder s, Object v, Class<?> type) throws IllegalAccessException {
        if (type.isPrimitive()) {
            if (type == boolean.class) s.append(((Boolean) v) ? '1' : '0');
            else if (type == char.class) s.append((int) (Character) v);
            else if (type == float.class) s.append('f').append(Float.floatToRawIntBits((Float) v));
            else if (type == double.class) s.append('d').append(Double.doubleToRawLongBits((Double) v));
            else s.append(((Number) v).longValue());
            return;
        }
        if (v == null) { s.append("null"); return; }
        if (type.isArray()) {
            Class<?> c = type.getComponentType();
            int n = Array.getLength(v);
            if (c.isPrimitive()) {
                long h = FNV0;
                for (int i = 0; i < n; i++) h = fnv(h, elem(v, i, c));
                s.append('#').append(n).append(':').append(h);
                return;
            }
            s.append('[');
            for (int i = 0; i < n; i++) {
                if (i > 0) s.append(',');
                Object e = Array.get(v, i);
                fmt(s, e, e == null ? c : e.getClass());
            }
            s.append(']');
            return;
        }
        if (HASHED_SET.contains(type)) {
            StringBuilder inner = new StringBuilder();
            dump(inner, v, type);
            s.append("{h:").append(fnvString(inner.toString())).append('}');
            return;
        }
        if (DUMPED_SET.contains(type)) {
            s.append('{');
            dump(s, v, type);
            s.append('}');
            return;
        }
        s.append("obj");
    }

    // instance fields of the class and its rt4 superclasses (not the list links of Node/SecondaryNode)
    static List<Field> fields(Class<?> c) {
        List<Field> out = new ArrayList<>();
        Set<String> seen = new HashSet<>();
        for (Class<?> k = c; k != null && k != Object.class && k != Node.class && k != SecondaryNode.class; k = k.getSuperclass())
            for (Field f : k.getDeclaredFields())
                if (!Modifier.isStatic(f.getModifiers()) && !f.isSynthetic() && seen.add(f.getName())) {
                    f.setAccessible(true);
                    out.add(f);
                }
        out.sort(Comparator.comparing(Field::getName));
        return out;
    }

    static void dump(StringBuilder s, Object o, Class<?> c) throws IllegalAccessException {
        boolean first = true;
        for (Field f : fields(c)) {
            if (!first) s.append(' ');
            first = false;
            s.append(f.getName()).append('=');
            fmt(s, f.get(o), f.getType());
        }
    }

    static PrintWriter out;

    interface Item { Object get(int id) throws Exception; }

    static void list(String name, List<Integer> ids, Item g) {
        out.println("# " + name + " " + ids.size());
        for (int id : ids) {
            StringBuilder s = new StringBuilder().append(id).append(' ');
            try {
                Object o = g.get(id);
                if (o instanceof String) s.append((String) o);
                else fmt(s, o, o == null ? Object.class : o.getClass());
            } catch (Throwable t) {
                s.setLength(0);
                s.append(id).append(" ERR ").append(t.getClass().getSimpleName());
            }
            out.println(s);
        }
    }

    static List<Integer> groups(Js5 a) {
        List<Integer> ids = new ArrayList<>();
        for (int g = 0; g < a.capacity(); g++) if (a.getGroupCapacity(g) > 0) ids.add(g);
        return ids;
    }

    static List<Integer> range(int n) {
        List<Integer> ids = new ArrayList<>();
        for (int i = 0; i < n; i++) ids.add(i);
        return ids;
    }

    static String pixels() {
        long h = FNV0;
        for (int p : SoftwareRaster.pixels) h = fnv(h, p);
        return "#" + SoftwareRaster.pixels.length + ":" + h;
    }

    static final String[] TEXTS = {
            "The quick brown fox jumps over the lazy dog 0123456789",
            "<col=ff0000>Red</col> and <col=00ff00>green</col> <u=ffffff>underlined</u> <str>struck</str>",
            "Symbols: !\"$%^&*()_+-={}[]:@~;'#<gt><lt>?,./ £€",
            "<img=0> image tag <img=5>",
    };

    public static void main(String[] args) throws Exception {
        File dir = new File(args[0]);
        dat = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.dat2"), "r", -1L), 5200, 0);
        BufferedFile idx255 = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx255"), "r", -1L), 6000, 0);
        master = new Cache(255, dat, idx255, 500000);
        Js5[] a = new Js5[28];
        for (int i : new int[]{0, 1, 7, 8, 9, 13, 20, 26}) a[i] = js5(dir, i);
        out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(args[1]), StandardCharsets.UTF_8)));

        Js5 models = a[7], sprites = a[8];
        list("RawModel", groups(models), id -> RawModel.create(models, id));

        SeqTypeList.init(a[1], a[20], a[0]);
        list("AnimFrameset", groups(a[0]), SeqTypeList::getAnimFrameset);

        list("SoftwareSprite", groups(sprites), id -> SpriteLoader.loadSoftwareSprites(id, sprites));
        list("SoftwareIndexedSprite", groups(sprites), id -> SpriteLoader.loadSoftwareIndexedSpritesAutoDetect(id, sprites));

        int textures = new Buffer(a[26].fetchFile(0, 0)).g2();
        Js5GlTextureProvider high = new Js5GlTextureProvider(a[9], a[26], sprites, 20, false);
        list("Texture", range(textures), id -> high.getPixels(id));
        Js5GlTextureProvider low = new Js5GlTextureProvider(a[9], a[26], sprites, 20, true);
        list("TextureLow", range(textures), id -> low.getPixels(id));

        Sprites.init(sprites);
        Fonts.load(a[13], sprites);
        Font[] fonts = {Fonts.p11Full, Fonts.p12Full, Fonts.b12Full};
        int[] raster = new int[512 * 96];
        SoftwareRaster.setSize(raster, 512, 96);
        List<Integer> cases = range(fonts.length * TEXTS.length * 4);
        list("Text", cases, id -> {
            Font f = fonts[id / (TEXTS.length * 4)];
            JagString t = JagString.parse(TEXTS[id / 4 % TEXTS.length]);
            SoftwareRaster.clear();
            switch (id % 4) {
                case 0: f.renderLeft(t, 3, 20, 0xffff00, 0); break;
                case 1: f.renderCenter(t, 256, 40, 0x00ffff, -1); break;
                case 2: f.renderRight(t, 500, 60, 0xffffff, 0x123456); break;
                default: f.renderWave(t, 256, 80, 0xff8000, 7); break;
            }
            return f.getStringWidth(t) + " " + pixels();
        });
        out.close();

        if (args.length > 2) emitCpp(Paths.get(args[2]));
    }

    // ---- C++ dumpers ----

    static void emitCpp(Path dir) throws IOException {
        java.util.Map<String, String> renames = new HashMap<>();
        for (String l : Files.readAllLines(Paths.get("tools/java2cpp/renames.tsv"))) {
            String[] c = l.split("\t");
            if (c.length == 4 && c[1].equals("field")) renames.put(c[0] + "." + c[2], c[3]);
        }
        StringBuilder d = new StringBuilder("// Generated by tools/java-oracle/AssetOracle.java: do not edit.\n");
        StringBuilder b = new StringBuilder(d);
        for (Class<?> c : DUMPED) {
            String n = c.getSimpleName();
            d.append("static void dump_").append(n).append("(std::string& s, const jvm::Ref<rt4::").append(n).append(">& o);\n");
            if (HASHED_SET.contains(c))
                d.append("inline void fmt(std::string& s, const jvm::Ref<rt4::").append(n)
                        .append(">& o) { if (o == nullptr) { s += \"null\"; return; } std::string t; dump_").append(n)
                        .append("(t, o); s += \"{h:\" + std::to_string((long long)fnvString(t)) + \"}\"; }\n");
            else
                d.append("inline void fmt(std::string& s, const jvm::Ref<rt4::").append(n)
                        .append(">& o) { if (o == nullptr) { s += \"null\"; return; } s += '{'; dump_").append(n).append("(s, o); s += '}'; }\n");
            b.append("\nstatic void dump_").append(n).append("(std::string& s, const jvm::Ref<rt4::").append(n).append(">& o) {\n");
            boolean first = true;
            for (Field f : fields(c)) {
                String owner = f.getDeclaringClass().getSimpleName();
                String cpp = renames.getOrDefault(owner + "." + f.getName(), f.getName());
                b.append("    s += \"").append(first ? "" : " ").append(f.getName()).append("=\"; fmt(s, o->").append(cpp).append(");\n");
                first = false;
            }
            b.append("}\n");
        }
        Files.write(dir.resolve("asset_dump_decl.inc"), d.toString().getBytes(StandardCharsets.UTF_8));
        Files.write(dir.resolve("asset_dump.inc"), b.toString().getBytes(StandardCharsets.UTF_8));
    }
}
