// 2D drawing oracle: raster primitives, sprites (Sprites.load's sets) and fonts, drawn by the software
// raster (SD) or by GlRaster/GlSprite/GlFont into an offscreen OpenGL framebuffer (--hd), one frame
// per case, and prints a hash of each frame's pixels. tests/unit/test_ui.cpp does the same with the
// C++ port.
//
//   java --add-opens java.base/java.lang=ALL-UNNAMED -cp build-oracle/classes:<jogl jars> \
//       tools/java-oracle/UiOracle.java <cache dir> <out.txt> [--hd] [<image dir>]
//
// The HD golden only holds for the GL driver that wrote it. With an image directory it also writes
// every frame as [hd-]<case>.ppm.
import com.jogamp.opengl.*;
import rt4.*;

import java.io.*;
import java.lang.reflect.Method;
import java.nio.IntBuffer;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.zip.CRC32;

public class UiOracle {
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

    static final long FNV0 = 0xcbf29ce484222325L;

    static long fnv(long h, long v) {
        for (int i = 0; i < 8; i++) {
            h ^= (v >>> (8 * i)) & 0xFF;
            h *= 0x100000001b3L;
        }
        return h;
    }

    static void initAllClasses(File classes) {
        File[] files = new File(classes, "rt4").listFiles();
        Arrays.sort(files);
        for (File f : files) {
            String n = f.getName();
            if (!n.endsWith(".class")) continue;
            try {
                Class.forName("rt4." + n.substring(0, n.length() - 6), true, UiOracle.class.getClassLoader());
            } catch (Throwable t) {
                // AWT/JOGL-dependent classes
            }
        }
    }

    static final int W = 512, H = 334;
    static final int BACKGROUND = 0x203040;

    static final String[] TEXTS = {
            "The quick brown fox jumps over the lazy dog 0123456789",
            "<col=ff0000>Red</col> and <col=00ff00>green</col> <u=ffffff>underlined</u> <str>struck</str>",
            "<img=0> image tag <img=1> and <shad=000000>shadowed</shad>",
            "A paragraph long enough to wrap over several lines of the box, to exercise line splitting and the alignment of every line.",
    };

    static boolean hd;
    static int[] pixels = new int[W * H];

    static Object invokeGlRenderer(String name) throws Exception {
        Method m = GlRenderer.class.getDeclaredMethod(name);
        m.setAccessible(true);
        return m.invoke(null);
    }

    // SceneOracle.initGl: GlRenderer.init without a canvas, into a JOGL offscreen (FBO) drawable
    static void initGl() throws Exception {
        GLProfile profile = GLProfile.get(GLProfile.GL3bc);
        GLCapabilities caps = new GLCapabilities(profile);
        caps.setOnscreen(false);
        caps.setFBO(true);
        caps.setAlphaBits(8);
        caps.setDepthBits(24);
        GLOffscreenAutoDrawable drawable = GLDrawableFactory.getFactory(profile).createOffscreenAutoDrawable(null, caps, null, W, H);
        drawable.display();
        if (drawable.getContext().makeCurrent() == GLContext.CONTEXT_NOT_CURRENT) throw new IllegalStateException("no GL context");
        GlRenderer.gl = GLContext.getCurrentGL().getGL2();
        GlRenderer.gl.glLineWidth(1.0F);
        GlRenderer.enabled = true;
        GlRenderer.canvasWidth = W;
        GlRenderer.canvasHeight = H;
        int result = (Integer) invokeGlRenderer("checkContext");
        if (result != 0) throw new IllegalStateException("checkContext " + result);
        invokeGlRenderer("initDefaultTexture");
        invokeGlRenderer("initGlState");
        GlRenderer.gl.glClear(GL2.GL_COLOR_BUFFER_BIT);
    }

    static void readPixels() {
        GL2 gl = GlRenderer.gl;
        gl.glFinish();
        IntBuffer buf = IntBuffer.allocate(W * H);
        gl.glReadPixels(0, 0, W, H, GL2.GL_BGRA, GL2.GL_UNSIGNED_INT_8_8_8_8_REV, buf);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pixels[y * W + x] = buf.get((H - 1 - y) * W + x) & 0xFFFFFF;
    }

    // The client picks GlRaster or SoftwareRaster at each call site; so do these.
    static void fillRect(int x, int y, int w, int h, int color) {
        if (hd) GlRaster.fillRect(x, y, w, h, color);
        else SoftwareRaster.fillRect(x, y, w, h, color);
    }

    static void fillRectAlpha(int x, int y, int w, int h, int color, int alpha) {
        if (hd) GlRaster.fillRectAlpha(x, y, w, h, color, alpha);
        else SoftwareRaster.fillRectAlpha(x, y, w, h, color, alpha);
    }

    static void drawRect(int x, int y, int w, int h, int color) {
        if (hd) GlRaster.drawRect(x, y, w, h, color);
        else SoftwareRaster.drawRect(x, y, w, h, color);
    }

    static void drawRectAlpha(int x, int y, int w, int h, int color, int alpha) {
        if (hd) GlRaster.drawRectAlpha(x, y, w, h, color, alpha);
        else SoftwareRaster.drawRectAlpha(x, y, w, h, color, alpha);
    }

    static void drawHorizontalLine(int x, int y, int length, int color) {
        if (hd) GlRaster.drawHorizontalLine(x, y, length, color);
        else SoftwareRaster.drawHorizontalLine(x, y, length, color);
    }

    static void drawVerticalLine(int x, int y, int length, int color) {
        if (hd) GlRaster.drawVerticalLine(x, y, length, color);
        else SoftwareRaster.drawVerticalLine(x, y, length, color);
    }

    static void drawLine(int x1, int y1, int x2, int y2, int color) {
        if (hd) GlRaster.drawLine(x1, y1, x2, y2, color);
        else SoftwareRaster.drawLine(x1, y1, x2, y2, color);
    }

    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int width) {
        if (hd) GlRaster.drawThickLine(x1, y1, x2, y2, color, width);
        else SoftwareRaster.drawThickLine(x1, y1, x2, y2, color, width);
    }

    static void setClip(int left, int top, int right, int bottom) {
        if (hd) GlRaster.setClip(left, top, right, bottom);
        else SoftwareRaster.setClip(left, top, right, bottom);
    }

    static void resetClip() {
        if (hd) GlRaster.resetClipRegion();
        else SoftwareRaster.resetClip();
    }

    interface Draw {
        void run();
    }

    static final List<String> names = new ArrayList<>();
    static final List<Draw> draws = new ArrayList<>();

    static void add(String name, Draw draw) {
        names.add(name);
        draws.add(draw);
    }

    static void addSprite(String name, Sprite s) {
        if (s == null) return;
        add(name + "-render", () -> s.render(40, 30));
        add(name + "-alpha", () -> s.renderAlpha(40, 30, 128));
        add(name + "-resized", () -> s.renderResized(20, 20, s.width * 3, s.height * 2));
        add(name + "-resizedalpha", () -> s.renderAlpha(20, 20, s.width * 2, s.height * 3, 96));
        add(name + "-flip", () -> s.renderHorizontalFlip(60, 40));
        add(name + "-angled", () -> s.renderAngled(100, 300, 4096, 120));
        add(name + "-angledzoom", () -> s.renderAngled(150, 1400, 8192, 200));
        add(name + "-pixels", () -> s.drawPixels(70, 50));
        add(name + "-edges", () -> {
            s.render(-s.width / 2, -s.height / 2);
            s.render(W - s.width / 2, H - s.height / 2);
        });
    }

    static void addIndexed(String name, IndexedSprite s) {
        if (s == null) return;
        add(name + "-transparent", () -> s.renderTransparent(30, 25));
        add(name + "-alpha", () -> s.renderAlpha(30, 25, 100));
    }

    static void addFont(String name, Font f) {
        for (int t = 0; t < TEXTS.length; t++) {
            JagString text = JagString.parse(TEXTS[t]);
            String n = name + "-t" + t;
            add(n + "-left", () -> f.renderLeft(text, 3, 20, 0xffff00, 0));
            add(n + "-center", () -> f.renderCenter(text, 256, 40, 0x00ffff, -1));
            add(n + "-right", () -> f.renderRight(text, 500, 60, 0xffffff, 0x123456));
            add(n + "-wave", () -> f.renderWave(text, 256, 80, 0xff8000, 7));
            add(n + "-wave2", () -> f.renderWave2(text, 256, 100, 0x80ff00, 13));
            add(n + "-shake", () -> f.renderShake(text, 256, 120, 0xff00ff, 5, 40));
            add(n + "-box", () -> f.drawInterfaceText(text, 20, 140, 300, 120, 0xffffff, 0, 0, 1, 1));
            add(n + "-boxalpha", () -> f.drawInterfaceText(text, 200, 150, 260, 150, 0xffc000, -1, 128, 2, 2));
            add(n + "-paragraph", () -> f.renderParagraphAlpha(text, 10, 200, 240, 120, 0x00ff80, 0, 0, 0, 14));
            add(n + "-clipped", () -> {
                setClip(100, 30, 300, 70);
                f.renderLeft(text, 90, 50, 0xffffff, 0);
                resetClip();
            });
        }
    }

    public static void main(String[] args) throws Exception {
        File dir = new File(args[0]);
        PrintWriter out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(args[1]), StandardCharsets.UTF_8)));
        File images = null;
        for (int i = 2; i < args.length; i++) {
            if (args[i].equals("--hd")) hd = true;
            else images = new File(args[i]);
        }
        initAllClasses(new File("build-oracle/classes"));  // run from the repository root

        dat = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.dat2"), "r", -1L), 5200, 0);
        BufferedFile idx255 = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx255"), "r", -1L), 6000, 0);
        master = new Cache(255, dat, idx255, 500000);
        Js5 sprites = js5(dir, 8), fonts = js5(dir, 13);

        SoftwareRaster.setSize(pixels, W, H);
        if (hd) initGl();
        // client.load: sprite ids, fonts, the sprite sets (GL or software by GlRenderer.enabled)
        Sprites.init(sprites);
        Fonts.load(fonts, sprites);
        Sprites.load(sprites);

        add("fillrect", () -> fillRect(10, 10, 100, 50, 0xff0000));
        add("fillrect-alpha", () -> fillRectAlpha(50, 30, 200, 100, 0x00ff00, 128));
        add("fillrect-edges", () -> {
            fillRect(-20, -20, 60, 60, 0xffffff);
            fillRect(W - 30, H - 30, 60, 60, 0xffff00);
        });
        add("drawrect", () -> drawRect(5, 5, 300, 200, 0xffffff));
        add("drawrect-alpha", () -> drawRectAlpha(20, 20, 100, 100, 0x8080ff, 64));
        add("hline", () -> drawHorizontalLine(0, 100, W, 0xffff00));
        add("vline", () -> drawVerticalLine(200, 0, H, 0x00ffff));
        add("line-diagonal", () -> drawLine(0, 0, W - 1, H - 1, 0xff00ff));
        add("line-antidiagonal", () -> drawLine(W - 1, 0, 0, H - 1, 0xff8040));
        add("line-steep", () -> drawLine(100, 10, 130, 300, 0xffffff));
        add("line-shallow", () -> drawLine(10, 200, 500, 230, 0x40ff40));
        add("line-thick", () -> drawThickLine(10, 300, 480, 200, 0xffffff, 5));
        add("clip", () -> {
            setClip(100, 80, 300, 200);
            fillRect(0, 0, W, H, 0x808080);
            drawLine(0, 0, W - 1, H - 1, 0xff0000);
            resetClip();
        });

        for (int i = 0; i < 3 && i < Sprites.hitmarks.length; i++) addSprite("hitmark" + i, Sprites.hitmarks[i]);
        addSprite("hitbar0", Sprites.hitbars[0]);
        addSprite("headiconpk0", Sprites.headiconPks[0]);
        addSprite("headiconprayer1", Sprites.headiconPrayers[1]);
        addSprite("headhint0", Sprites.headhints[0]);
        addSprite("mapmarkhint0", Sprites.mapmarkhints[0]);
        addSprite("cross0", Sprites.crosses[0]);
        addSprite("mapdot1", Sprites.mapdots[1]);
        addSprite("mapflag", Sprites.mapflags);
        addSprite("compass", Sprites.compass);
        addSprite("hintmapedge0", Sprites.hintMapEdge[0]);
        for (int i = 0; i < 2 && i < Sprites.scrollbars.length; i++) addIndexed("scrollbar" + i, Sprites.scrollbars[i]);
        for (int i = 0; i < 2 && i < Sprites.nameIcons.length; i++) addIndexed("nameicon" + i, Sprites.nameIcons[i]);

        addFont("p11", Fonts.p11Full);
        addFont("p12", Fonts.p12Full);
        addFont("b12", Fonts.b12Full);

        for (int c = 0; c < draws.size(); c++) {
            if (hd) GlRaster.clear();
            else SoftwareRaster.clear();
            fillRect(0, 0, W, H, BACKGROUND);
            draws.get(c).run();
            if (hd) readPixels();
            long h = FNV0;
            for (int p : pixels) h = fnv(h, p);
            out.println(names.get(c) + " " + h);
            if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + names.get(c) + ".ppm"), pixels);
        }
        out.close();
    }

    static void writePpm(File f, int[] px) throws IOException {
        try (OutputStream o = new BufferedOutputStream(new FileOutputStream(f))) {
            o.write(("P6\n" + W + " " + H + "\n255\n").getBytes(StandardCharsets.US_ASCII));
            for (int p : px) {
                o.write(p >> 16 & 0xFF);
                o.write(p >> 8 & 0xFF);
                o.write(p & 0xFF);
            }
        }
    }
}
