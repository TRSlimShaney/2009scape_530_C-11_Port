// SD scene oracle: loads map regions (Lumbridge, also with the low-detail preferences, and Port
// Sarim) the way LoginManager.rebuildMap does for SD (readStaticTerrain, readStaticLocs, SceneGraph.buildScene), then renders a set of
// camera views with the software renderer (SceneGraph.setPlainTile, the draw renderGameScene
// does, with NPCs posed on an idle frame added through addNpcsToScene) and prints a hash of the
// scene state and of each frame's pixels.
// tests/unit/test_scene.cpp does the same with the C++ port.
//
//   java --add-opens java.base/java.lang=ALL-UNNAMED -cp build-oracle/classes:<jogl jars> \
//       tools/java-oracle/SceneOracle.java <cache dir> <out.txt> [<image dir>]
//
// With an image directory it also writes each view as <pass>-view<N>.ppm. Math.random() is reseeded
// (through its java.util.Random) right before the scene is built, after every rt4 class has been
// initialised, so both clients draw the same random numbers from there on.
import rt4.*;

import java.io.*;
import java.lang.reflect.Field;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.zip.CRC32;

public class SceneOracle {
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

    static void seedMathRandom(long seed) throws Exception {
        Class<?> holder = Class.forName("java.lang.Math$RandomNumberGeneratorHolder");
        Field f = holder.getDeclaredField("randomNumberGenerator");
        f.setAccessible(true);
        ((Random) f.get(null)).setSeed(seed);
    }

    // Java initialises classes lazily, the port all at start (clinitAll): initialise every rt4 class
    // first so no static initializer draws random numbers after the reseed.
    static void initAllClasses(File classes) {
        File[] files = new File(classes, "rt4").listFiles();
        Arrays.sort(files);
        for (File f : files) {
            String n = f.getName();
            if (!n.endsWith(".class")) continue;
            try {
                Class.forName("rt4." + n.substring(0, n.length() - 6), true, SceneOracle.class.getClassLoader());
            } catch (Throwable t) {
                // AWT/JOGL-dependent classes: not used by the SD scene
            }
        }
    }

    // A pass loads the regions around a central zone (13x13 zones: 2x2 regions here) with a set of
    // preferences. Lumbridge: zone (406, 406), regions 50-51 x 50-51, world tiles 3200-3303.
    // Port Sarim: zone (374, 398), regions 46-47 x 49-50. low: the low-detail preferences.
    static final Object[][] PASSES = {
            {"lumbridge", 406, 406, false},
            {"lumbridge-low", 406, 406, true},
            {"port-sarim", 374, 398, false},
    };
    static final int W = 512, H = 334;

    // local tile x, y, height above the ground, pitch, yaw
    static final int[][] VIEWS = {
            {21, 16, 1200, 383, 0},
            {21, 4, 700, 256, 1024},
            {21, 30, 700, 256, 0},
            {8, 16, 600, 200, 1536},
            {36, 16, 600, 200, 512},
            {50, 50, 900, 300, 300},
            {80, 70, 900, 300, 1700},
            {21, 16, 400, 128, 900},
            {21, 22, 600, 230, 1024},
            {21, 9, 600, 230, 0},
            {21, 14, 2400, 383, 0},
            {29, 6, 900, 256, 0},
    };

    // NPCs spawned in every pass (as LoginManager.decodeNpcFiles does), posed on their idle animation:
    // type id, local tile x, y, direction (PathingEntity.ANGLES index), idle frame
    static final int[][] NPCS = {
            {0, 19, 15, 0, 0},
            {1, 21, 14, 2, 1},
            {4, 23, 15, 4, 2},
            {41, 20, 18, 6, 3},
            {81, 24, 18, 1, 0},
            {278, 18, 18, 3, 5},
            {741, 22, 17, 5, 2},
            {53, 27, 14, 7, 1},
            {50, 15, 13, 0, 4},
    };

    static PrintWriter out;

    static long hash3(int[][][] a) {
        long h = FNV0;
        for (int[][] b : a) for (int[] c : b) for (int v : c) h = fnv(h, v);
        return h;
    }

    static long hash3(byte[][][] a) {
        long h = FNV0;
        for (byte[][] b : a) for (byte[] c : b) for (byte v : c) h = fnv(h, v);
        return h;
    }

    public static void main(String[] args) throws Exception {
        File dir = new File(args[0]);
        out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(args[1]), StandardCharsets.UTF_8)));
        File images = args.length > 2 ? new File(args[2]) : null;
        initAllClasses(new File("build-oracle/classes"));  // run from the repository root

        dat = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.dat2"), "r", -1L), 5200, 0);
        BufferedFile idx255 = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx255"), "r", -1L), 6000, 0);
        master = new Cache(255, dat, idx255, 500000);
        Js5[] a = new Js5[28];
        for (int i : new int[]{0, 1, 2, 5, 7, 8, 9, 16, 17, 18, 19, 20, 21, 22, 26}) a[i] = js5(dir, i);

        // client.mainLoad: config lists, collision maps
        FloTypeList.init(a[2]);
        FluTypeList.init(a[2]);
        LocTypeList.init(a[16], a[7]);
        NpcTypeList.init(a[7], a[18]);
        ObjTypeList.init(a[19], null, a[7]);
        SeqTypeList.init(a[1], a[20], a[0]);
        BasTypeList.init(a[2]);
        SpotAnimTypeList.init(a[7], a[21]);
        VarbitTypeList.init(a[22]);
        VarpTypeList.init(a[2]);
        LightTypeList.init(a[2]);
        for (int i = 0; i < 4; i++) PathFinder.collisionMaps[i] = new CollisionMap(104, 104);
        int[] pixels = new int[W * H];
        SoftwareRaster.setSize(pixels, W, H);

        boolean textures = Preferences.highDetailTextures, groundTextures = Preferences.manyGroundTextures;
        boolean decor = Preferences.showGroundDecorations;
        int shadows = Preferences.sceneryShadowsType;
        boolean characterShadows = Preferences.characterShadowsOn;
        for (Object[] pass : PASSES) {
            String name = (String) pass[0];
            int zoneX = (Integer) pass[1], zoneY = (Integer) pass[2];
            boolean low = (Boolean) pass[3];
            Preferences.highDetailTextures = low ? false : textures;
            Preferences.manyGroundTextures = low ? false : groundTextures;
            Preferences.showGroundDecorations = low ? false : decor;
            Preferences.sceneryShadowsType = low ? 0 : shadows;
            Preferences.characterShadowsOn = !low && characterShadows;
            out.println("pass " + name + " zone=" + zoneX + "," + zoneY + " low=" + low);

            // client.mainLoad: textures and brightness (setBrightness adds a random jitter)
            Rasteriser.unpackTextures(new Js5GlTextureProvider(a[9], a[26], a[8], 20, !Preferences.highDetailTextures));
            seedMathRandom(530L);
            Rasteriser.setBrightness(0.8F);

            // LoginManager.setupLoadingScreenRegion / loadRegion / rebuildMap, SD only, no NPCs
            SceneGraph.centralZoneX = zoneX;
            SceneGraph.centralZoneY = zoneY;
            SceneGraph.centralPlane = 0;
            Camera.originX = (zoneX - 6) * 8;
            Camera.originY = zoneY * 8 - 48;
            int[] zeroKey = new int[4];
            LoginManager.regionBitPacked = new int[4];
            LoginManager.mapFilesBuffer = new byte[4][];
            LoginManager.locationMapFilesBuffer = new byte[4][];
            int r = 0;
            for (int rx = (zoneX - 6) / 8; rx <= (zoneX + 6) / 8; rx++) {
                for (int ry = (zoneY - 6) / 8; ry <= (zoneY + 6) / 8; ry++) {
                    LoginManager.regionBitPacked[r] = (rx << 8) + ry;
                    int m = a[5].getGroupId(JagString.parse("m" + rx + "_" + ry));
                    int l = a[5].getGroupId(JagString.parse("l" + rx + "_" + ry));
                    LoginManager.mapFilesBuffer[r] = m == -1 ? null : a[5].fetchFile(m, 0);
                    LoginManager.locationMapFilesBuffer[r] = l == -1 ? null : a[5].fetchFile(l, zeroKey, 0);
                    byte[] md = LoginManager.mapFilesBuffer[r], ld = LoginManager.locationMapFilesBuffer[r];
                    out.println("region " + rx + "_" + ry + " m=" + (md == null ? -1 : md.length) + " l=" + (ld == null ? -1 : ld.length));
                    r++;
                }
            }

            SceneGraph.hueJitter = 0;
            SceneGraph.lightnessJitter = 0;
            seedMathRandom(530L);
            SceneGraph.init(25, false);
            for (int i = 0; i < 4; i++) PathFinder.collisionMaps[i].clear();
            for (int i = 0; i < 4; i++) for (int x = 0; x < 104; x++) for (int y = 0; y < 104; y++) SceneGraph.renderFlags[i][x][y] = 0;
            SceneGraph.load(false);
            LoginManager.readStaticTerrain(false);
            LoginManager.readStaticLocs(false);
            out.println("loaded heights=" + hash3(SceneGraph.surfaceTileHeights) + " flags=" + hash3(SceneGraph.renderFlags)
                    + " overlays=" + hash3(SceneGraph.tileOverlays) + " underlays=" + hash3(SceneGraph.tileUnderlays));
            SceneGraph.buildScene(PathFinder.collisionMaps, false);
            SceneGraph.setBaseLevel(SceneGraph.allLevelsAreVisible() ? 0 : SceneGraph.firstVisibleLevel);
            SceneGraph.unload();
            long col = FNV0;
            for (CollisionMap cm : PathFinder.collisionMaps) for (int[] row : cm.flags) for (int v : row) col = fnv(col, v);
            out.println("built firstVisibleLevel=" + SceneGraph.firstVisibleLevel + " heights=" + hash3(SceneGraph.surfaceTileHeights)
                    + " collision=" + col + " sceneryLen=" + SceneGraph.sceneryLen + " occluders=" + SceneGraph.occluderCount
                    + " jitter=" + SceneGraph.hueJitter + "," + SceneGraph.lightnessJitter
                    + " rng=" + Double.doubleToRawLongBits(Math.random()));

            for (int i = 0; i < NpcList.size; i++) NpcList.npcs[NpcList.ids[i]] = null;
            NpcList.size = 0;
            for (int n = 0; n < NPCS.length; n++) {
                int[] spec = NPCS[n];
                Npc npc = new Npc();
                NpcList.npcs[n] = npc;
                NpcList.ids[NpcList.size++] = n;
                npc.lastSeenLoop = client.loop;
                npc.setNpcType(NpcTypeList.get(spec[0]));
                npc.setSize(npc.type.size);
                npc.targetAngle = npc.currentAngle = PathingEntity.ANGLES[spec[3]];
                npc.turnSpeed = npc.type.rotationspeed;
                npc.basTypeId = npc.type.bastypeid;
                npc.teleport(npc.getSize(), spec[1], spec[2], true);
                int idle = npc.getBasType().idleAnimationId;
                int frames = 0;
                if (idle != -1) {
                    SeqType seq = SeqTypeList.get(idle);
                    frames = seq.frames == null ? 0 : seq.frames.length;
                    if (frames > 0) {
                        npc.movementSeqId = idle;
                        npc.movementSeqFrame = spec[4] % frames;
                        npc.movementSeqNextFrame = (spec[4] + 1) % frames;
                        npc.movementSeqDelayClock = 1;
                    }
                }
                out.println("npc " + spec[0] + " " + npc.type.name + " size=" + npc.type.size + " bas=" + npc.basTypeId + " idle=" + idle
                        + " frames=" + frames + " at=" + npc.xFine + "," + npc.yFine);
            }

            for (int v = 0; v < VIEWS.length; v++) {
                int[] view = VIEWS[v];
                int camX = view[0] * 128 + 64, camY = view[1] * 128 + 64;
                int camZ = SceneGraph.getTileHeight(0, camX, camY) - view[2];
                SoftwareRaster.setClip(0, 0, W, H);
                Rasteriser.prepare();
                SoftwareRaster.fillRect(0, 0, W, H, 0);
                // ScriptRunner.renderGameScene: entities are added to the scene for one frame
                ScriptRunner.clearTileEntityCounts();
                ScriptRunner.addNpcsToScene(true);
                ScriptRunner.addNpcsToScene(false);
                SceneGraph.setPlainTile(camX, camZ, camY, view[3], view[4], null, ScriptRunner.roofGroupMaxHeight, ScriptRunner.roofGroupMinX,
                        ScriptRunner.roofGroupMaxX, ScriptRunner.roofGroupMaxZ, ScriptRunner.roofGroupMinZ, 1, (byte) 1, camX >> 7, camY >> 7);
                long h = FNV0;
                for (int p : pixels) h = fnv(h, p);
                out.println("view " + v + " cam=" + camX + "," + camY + "," + camZ + " pitch=" + view[3] + " yaw=" + view[4] + " pixels=" + h);
                if (images != null) writePpm(new File(images, name + "-view" + v + ".ppm"), pixels);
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
