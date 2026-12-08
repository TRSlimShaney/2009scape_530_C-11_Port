// Interface oracle: draws interfaces as the top-level interface (as resetToLoginScreen sets up the
// login screen): layout, on-load CS2 scripts, animations and Cs1ScriptRunner's component drawing, with
// the software raster (SD) or GlRenderer into an offscreen framebuffer (--hd), and prints a hash of
// each frame. tests/unit/test_interfaces.cpp does the same with the C++ port.
//
//   java --add-opens java.base/java.lang=ALL-UNNAMED -cp build-oracle/classes:<jogl jars> \
//       tools/java-oracle/InterfaceOracle.java <cache dir> <out.txt> [--hd] [<image dir>]
//
// The HD golden only holds for the GL driver that wrote it. With an image directory it also writes
// every frame as [hd-]<interface>-<frame>.ppm.
import com.jogamp.opengl.*;
import rt4.*;

import java.io.*;
import java.lang.reflect.Method;
import java.nio.IntBuffer;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.zip.CRC32;

public class InterfaceOracle {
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
                Class.forName("rt4." + n.substring(0, n.length() - 6), true, InterfaceOracle.class.getClassLoader());
            } catch (Throwable t) {
                // AWT/JOGL-dependent classes
            }
        }
    }


    static final int W = 765, H = 503;
    static boolean hd;
    static int[] pixels = new int[W * H];

    // Interfaces drawn as the top-level interface, as resetToLoginScreen sets one up: inventory, skills,
    // equipment, magic, prayer, options, emotes, logout, chatbox; the login screen is added by name.
    // The game frames (548, 746) are left out: their viewport component draws the game scene.
    static final int[] INTERFACES = {149, 320, 387, 192, 271, 261, 464, 182, 137};
    static final int FRAMES = 3, CYCLES_PER_FRAME = 25;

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


    static void seedMathRandom(long seed) throws Exception {
        Class<?> holder = Class.forName("java.lang.Math$RandomNumberGeneratorHolder");
        java.lang.reflect.Field f = holder.getDeclaredField("randomNumberGenerator");
        f.setAccessible(true);
        ((Random) f.get(null)).setSeed(seed);
    }

    // InterfaceList.updateLoginScreen's drawing part, every rectangle redrawn
    static void renderFrame() {
        ScriptRunner.forceRedrawAllRectangles();
        for (int i = 0; i < InterfaceList.rectangles; i++) {
            if (InterfaceList.rectangleDirty[i]) InterfaceList.rectangleRedraw[i] = true;
            InterfaceList.rectangleDirtySnapshot[i] = InterfaceList.rectangleDirty[i];
            InterfaceList.rectangleDirty[i] = false;
        }
        for (int i = 0; i < 100; i++) InterfaceList.rectangleRedraw[i] = true;
        InterfaceList.currentRenderLoop = client.loop;
        if (hd) {
            GlRaster.clear();
            ScriptRunner.glSceneNeedsRender = true;
        } else {
            SoftwareRaster.clear();
        }
        InterfaceList.viewportX = -1;
        InterfaceList.rectangles = 0;
        Cs1ScriptRunner.renderTopLevelInterface();
        if (hd) {
            GlRaster.resetClipRegion();
            readPixels();
        } else {
            SoftwareRaster.resetClip();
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
        Js5[] a = new Js5[29];
        for (int i = 0; i <= 28; i++) a[i] = js5(dir, i);
        client.js5Archive0 = a[0]; client.js5Archive1 = a[1]; client.js5Archive2 = a[2]; client.js5Archive3 = a[3];
        client.js5Archive4 = a[4]; client.js5Archive5 = a[5]; client.js5Archive6 = a[6]; client.js5Archive7 = a[7];
        client.js5Archive8 = a[8]; client.js5Archive9 = a[9]; client.js5Archive10 = a[10]; client.js5Archive11 = a[11];
        client.js5Archive12 = a[12]; client.js5Archive13 = a[13]; client.js5Archive14 = a[14]; client.js5Archive15 = a[15];
        client.js5Archive16 = a[16]; client.js5Archive17 = a[17]; client.js5Archive18 = a[18]; client.js5Archive19 = a[19];
        client.js5Archive20 = a[20]; client.js5Archive21 = a[21]; client.js5Archive22 = a[22]; client.js5Archive23 = a[23];
        client.js5Archive24 = a[24]; client.js5Archive25 = a[25]; client.js5Archive26 = a[26]; client.js5Archive27 = a[27];

        GameShell.canvasWidth = W;
        GameShell.canvasHeight = H;
        SoftwareRaster.setSize(pixels, W, H);
        if (hd) initGl();
        // client.load / mainLoad
        Sprites.init(a[8]);
        Fonts.load(a[13], a[8]);
        ParamTypeList.init(a[2]);
        FloTypeList.init(a[2]);
        FluTypeList.init(a[2]);
        IdkTypeList.init(a[7], a[2]);
        LocTypeList.init(a[16], a[7]);
        NpcTypeList.init(a[7], a[18]);
        ObjTypeList.init(a[19], Fonts.p11FullSoftware, a[7]);
        StructTypeList.init(a[2]);
        SeqTypeList.init(a[1], a[20], a[0]);
        BasTypeList.init(a[2]);
        SpotAnimTypeList.init(a[7], a[21]);
        VarbitTypeList.init(a[22]);
        VarpTypeList.init(a[2]);
        InterfaceList.init(a[13], a[8], a[3], a[7]);
        InvTypeList.init(a[2]);
        EnumTypeList.init(a[17]);
        LightTypeList.init(a[2]);
        CursorTypeList.init(a[2], a[8]);
        MsiTypeList.init(a[2], a[8]);
        Equipment.init();
        Sprites.load(a[8]);
        Js5GlTextureProvider textureProvider = new Js5GlTextureProvider(a[9], a[26], a[8], 20, !Preferences.highDetailTextures);
        Rasteriser.unpackTextures(textureProvider);
        if (hd) textureProvider.setCapacity(200);
        seedMathRandom(530L);
        Rasteriser.setBrightness(0.7F);  // mainLoad, Preferences.brightness 3
        if (hd) MaterialManager.initNoiseTextures();
        LoginManager.loginScreenId = a[3].getGroupId(JagString.parse("loginscreen"));
        PlayerList.self = new Player();
        PlayerList.self.xFine = 3000;
        PlayerList.self.yFine = 3000;

        int[] ids = new int[INTERFACES.length + 1];
        ids[0] = LoginManager.loginScreenId;
        System.arraycopy(INTERFACES, 0, ids, 1, INTERFACES.length);
        for (int id : ids) {
            seedMathRandom(id);
            client.loop = 0;
            // InterfaceList.resetToLoginScreen with this interface
            InterfaceList.topLevelInterface = -1;
            InterfaceList.openInterfaces = new HashTable(8);
            InterfaceList.reset();
            InterfaceList.topLevelInterface = id;
            String result = "ok";
            try {
                InterfaceList.layoutTopLevel(false);
                ScriptRunner.forceRedrawAllRectangles();
                InterfaceList.runOnLoadScripts(id);
            } catch (Throwable t) {
                result = t.getClass().getSimpleName();
            }
            int count = InterfaceList.components[id] == null ? -1 : InterfaceList.components[id].length;
            out.println("interface " + id + " components=" + count + " load=" + result);
            for (int f = 0; f < FRAMES; f++) {
                String r = "ok";
                try {
                    for (int c = 0; c < (f == 0 ? 0 : CYCLES_PER_FRAME); c++) {
                        client.loop++;
                        InterfaceList.updateAnimations(id);
                    }
                    renderFrame();
                } catch (Throwable t) {
                    r = t.getClass().getSimpleName();
                }
                long h = FNV0;
                for (int p : pixels) h = fnv(h, p);
                out.println("frame " + id + "." + f + " " + r + " pixels=" + h);
                if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + id + "-" + f + ".ppm"), pixels);
            }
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
