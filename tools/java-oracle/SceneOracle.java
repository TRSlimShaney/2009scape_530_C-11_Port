// SD scene oracle: loads map regions (Lumbridge, also with the low-detail preferences, and Port
// Sarim) the way LoginManager.rebuildMap does for SD (readStaticTerrain, readStaticLocs, SceneGraph.buildScene), then renders a set of
// camera views with the software renderer (SceneGraph.setPlainTile, the draw renderGameScene
// does, with NPCs and players posed on an animation frame, projectiles and spot anims added as
// renderGameScene adds them, three client cycles apart) and prints a hash of the
// scene state and of each frame's pixels.
// tests/unit/test_scene.cpp does the same with the C++ port.
//
//   java --add-opens java.base/java.lang=ALL-UNNAMED -cp build-oracle/classes:<jogl jars> \
//       tools/java-oracle/SceneOracle.java <cache dir> <out.txt> [--hd] [--game] [<image dir>]
//
// --hd renders with GlRenderer instead, into an offscreen OpenGL framebuffer, after the HD steps of
// GlRenderer.init, DisplayMode.setWindowMode and rebuildMap; its pixels depend on the GL driver, so
// that golden is only valid on the machine (and driver) that wrote it.
// --game draws the scene the way the client does in game instead: through a game frame interface
// (548 fixed, 746 resizable) whose viewport component calls ScriptRunner.renderGameScene, with the
// minimap built as SceneGraph.checkPlaneChange builds it and the compass, at 765x503.
// After the views it puts the mouse on probe points: the mini menu entries that picking and the
// components add, the hover tooltip, and the menu opened by a click (plain and styled) are checked.
// Then, in the Lumbridge pass, the server packets of tests/data/protocol530.txt (written by
// protocol-stream.py) arrive over an in-memory socket and Protocol.loop reads them, cycle by cycle.
// With an image directory it also writes each view as [hd-]<pass>-view<N>.ppm. Math.random() is reseeded
// (through its java.util.Random) right before the scene is built, after every rt4 class has been
// initialised, so both clients draw the same random numbers from there on.
import rt4.*;

import com.jogamp.opengl.*;

import java.io.*;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.nio.IntBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.lang.reflect.Constructor;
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
    static File cacheDir;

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
    static int W = 512, H = 334;
    static boolean game;

    // --game: top-level interface, camera yaw target, pitch target
    // Sub-interfaces opened into each frame as the server's IF_OPENSUB opens them
    // (Protocol.openTopLevelInterface): interface, frame component. Chatbox, chat settings, private
    // messages, the four orbs, then the 15 tabs (combat, skills, quests, inventory, equipment, prayer,
    // magic, summoning, friends, ignores, clan chat, options, emotes, music, notes); the chat itself
    // goes into the chatbox: 752:8, the 507x130 layer that fits it (752:9 is a 479x96 dialogue
    // layer, where the chat's input line at y=113 fell outside the clip and never took keys)
    static final int[] GAME_SUBS = {752, 751, 754, 748, 749, 750, 747, 92, 320, 274, 149, 387, 271, 192, 662, 550, 551, 589, 261, 464, 187, 34};
    static final int[] FIXED_SLOTS = {76, 14, 9, 70, 71, 72, 73, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97};
    static final int[] RESIZABLE_SLOTS = {70, 23, 71, 13, 14, 15, 16, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107};
    static final int CHAT = 137, CHAT_SLOT = 8;

    // The inventory (inv 93, shown by interface 149's one component) as UPDATE_INV_FULL fills it:
    // object id, count, ...
    static final int[] INVENTORY = {1351, 1, 590, 1, 303, 1, 315, 3, 1925, 1, 1931, 1, 2309, 1, 1265, 1, 1205, 1, 1277, 1,
            1171, 1, 841, 1, 882, 25, 556, 25, 558, 15, 995, 25, 995, 120000, 995, 12345678, 4151, 1, 1038, 1};
    // Chat messages as MESSAGE_GAME and public chat add them: sender (empty: none), type, text
    static final String[][] CHAT_LINES = {
            {"", "0", "Welcome to RuneScape."},
            {"Player 1", "2", "Hello world"},
            {"", "0", "You can't reach that."},
            {"Player 4", "2", "Selling bronze axes"},
    };

    // Overhead chat, hitmarks and health bars as the server's update blocks set them: entity (NPC
    // index, or -(player slot + 1)), chat colour, effect, loops left, hit type (-1: none), damage,
    // health bar (-1: none); the text is OVERHEAD_TEXT
    static final int[][] OVERHEADS = {
            {-2048, 0, 0, 150, 0, 0, 200},
            {-2, 1, 1, 150, 1, 12, 128},
            {-3, 9, 2, 100, 2, 5, -1},
            {-5, 10, 3, 80, -1, 0, 0},
            {0, 6, 4, 120, 1, 3, 30},
            {1, 11, 5, 60, -1, 0, 255},
            {4, 7, 0, 150, 0, 0, -1},
            {5, 8, 1, 40, 1, 99, 90},
    };
    static final String[] OVERHEAD_TEXT = {"Hello world", "Wave!", "Second wave", "Shaking", "Moo", "Sliding along", "Red flash", "Glowing"};

    static void setOverheads() {
        for (int i = 0; i < OVERHEADS.length; i++) {
            int[] spec = OVERHEADS[i];
            PathingEntity e = spec[0] >= 0 ? NpcList.npcs[spec[0]] : PlayerList.players[-spec[0] - 1];
            e.chatMessage = JagString.parse(OVERHEAD_TEXT[i]);
            e.chatColor = spec[1];
            e.chatEffect = spec[2];
            e.chatLoops = spec[3];
            if (spec[4] != -1) e.addHit(spec[4], client.loop, spec[5]);
            if (spec[6] != -1) {
                e.hitpointsBarVisibleUntil = client.loop + 300;
                e.hitpointsBar = spec[6];
            }
        }
    }

    // client.mainUpdate's hook loop: the high, then medium, then low priority requests, skipping those
    // whose created component has gone
    static void runHookRequests() {
        for (rt4.LinkedList list : new rt4.LinkedList[]{InterfaceList.highPriorityRequests, InterfaceList.mediumPriorityRequests, InterfaceList.lowPriorityRequests}) {
            for (HookRequest request = (HookRequest) list.removeHead(); request != null; request = (HookRequest) list.removeHead()) {
                Component source = request.source;
                if (source.createdComponentId >= 0) {
                    Component parent = InterfaceList.getComponent(source.overlayer);
                    if (parent == null || parent.createdComponents == null || parent.createdComponents.length <= source.createdComponentId
                            || source != parent.createdComponents[source.createdComponentId]) continue;
                }
                ScriptRunner.run(request);
            }
        }
    }

    static void fillInventory() {
        Component component = InterfaceList.getComponent(149 << 16);
        for (int i = 0; i < component.objTypes.length; i++) {
            component.objTypes[i] = 0;
            component.objCounts[i] = 0;
        }
        Inv.clearContainer(93);
        for (int slot = 0; slot < INVENTORY.length / 2; slot++) {
            component.objTypes[slot] = INVENTORY[slot * 2] + 1;
            component.objCounts[slot] = INVENTORY[slot * 2 + 1];
            Inv.updateContainer(INVENTORY[slot * 2], slot, INVENTORY[slot * 2 + 1], 93);
        }
        InterfaceList.redraw(component);
        InterfaceList.redrawActiveInterfaces();
    }

    static final int[][] GAME_VIEWS = {
            {548, 0, 128},
            {548, 1024, 383},
            {548, 600, 256},
            {746, 300, 300},
            {746, 1700, 200},
    };

    // Mini menu probes: frame interface, yaw target, pitch target, mouse x, y, styled menu (1: drawB),
    // keep (1: the spell or item the click selects stays selected for the next probe). After the
    // fixed frame's probes: the Magic tab (its click shows the spellbook), Wind Strike (a spell cast
    // on something: MiniMenu.startTargeting), then the first scene point again, with the spell's
    // entries
    static final int[][] MENU_PROBES = {
            {548, 600, 256, 178, 205, 0, 0},
            {548, 600, 256, 390, 250, 1, 0},
            {548, 600, 256, 380, 85, 0, 0},
            {548, 600, 256, 395, 105, 1, 0},
            {548, 600, 256, 580, 235, 0, 0},
            {548, 600, 256, 610, 370, 1, 0},
            {548, 600, 256, 740, 480, 0, 0},
            {548, 600, 256, 742, 185, 0, 0},
            {548, 600, 256, 595, 228, 0, 1},
            {548, 600, 256, 178, 205, 0, 0},
            {746, 300, 300, 440, 250, 1, 0},
            {746, 300, 300, 382, 128, 0, 0},
            {746, 1700, 200, 265, 90, 1, 0},
            {746, 1700, 200, 232, 215, 0, 0},
    };

    // Player options as the server's SET_PLAYER_OPTION sets them: slot (1-8), top (0: secondary), text
    static final Object[][] PLAYER_OPTIONS = {{1, 1, "Attack"}, {3, 1, "Follow"}, {4, 1, "Trade with"}, {6, 0, "Req Assist"}};

    // The styled menu as script op 5424 sets it (no script in the 530 cache uses it): fill colour,
    // fill transparency, highlight colour, highlight transparency, header fill/edge, bottom fill, side
    // fill, bottom edge sprites, text colour, highlighted text colour
    static final int[] STYLED_MENU = {0x5D5447, 64, 0xFFFFFF, 200, 23, 34, 802, 1012, 414, 0xFFFFFF, 0xFFFF00};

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

    // Players, given an appearance block as the server sends it and decoded by Player.decodeAppearance:
    // slot (2047 = self), local tile x, y, direction, female, identikit variant, npc id (-1: none),
    // action seq (-1: none), frame
    static final int[][] PLAYERS = {
            {2047, 21, 16, 0, 0, 0, -1, -1, 0},
            {1, 20, 16, 2, 1, 1, -1, -1, 3},
            {2, 22, 15, 4, 0, 2, -1, 422, 2},
            {3, 22, 19, 6, 0, 0, 41, -1, 1},
            {4, 21, 12, 1, 1, 0, -1, -1, 5},
    };
    // worn objects per player: equipment slot, object id, ...
    static final int[][] PLAYER_ITEMS = {
            {}, {}, {0, 1163, 3, 4587, 4, 1127, 5, 1201, 7, 1079}, {}, {1, 1007, 2, 1725, 3, 1205},
    };
    static final int PLAYER_BAS = 1426;

    // the variant-th selectable identikit of a feature
    static int identikit(int feature, int variant) {
        for (int id = 0; id < IdkTypeList.count; id++) {
            IdkType t = IdkTypeList.get(id);
            if (t != null && t.feature == feature && !t.disable && variant-- == 0) return id;
        }
        return -1;
    }

    static Buffer appearance(int[] spec, int[] items) {
        boolean female = spec[4] == 1;
        Buffer b = new Buffer(100);
        b.p1(female ? 1 : 0);
        b.p1(255);  // no skull
        b.p1(255);  // no prayer icon
        if (spec[6] != -1) {
            b.p2(65535);
            b.p2(spec[6]);
            b.p1(0);
        } else {
            for (int slot = 0; slot < 12; slot++) {
                int obj = -1;
                for (int i = 0; i < items.length; i += 2) if (items[i] == slot) obj = items[i + 1];
                if (obj != -1) {
                    int index = 0;
                    while (Equipment.objIds[index] != obj) index++;
                    b.p2(32768 + index);
                    continue;
                }
                int kit = -1;
                for (int k = 0; k < 7; k++) {
                    if (PlayerAppearance.BASE_PART_MAP[k] == slot) {
                        kit = identikit((female ? PlayerAppearance.FEMALE_FEATURES : PlayerAppearance.MALE_FEATURES)[k], spec[5]);
                    }
                }
                if (kit == -1) b.p1(0);
                else b.p2(256 + kit);
            }
        }
        for (int i = 0; i < 5; i++) b.p1((spec[5] * 3 + i) % 4);
        b.p2(PLAYER_BAS);
        b.p8(5000000L + spec[0]);
        b.p1(3);  // combat level
        b.p1(3);  // with summoning
        b.p1(255);  // no combat range
        b.p1(0);  // no area sound
        return b;
    }

    // Projectiles, created as Protocol's PROJANIM packets do: spot anim, source tile x, y, target tile
    // x, y, target (>0: NPC index + 1, <0: -(player slot + 1)), source height, target height, start
    // delay, end delay, elevation pitch (-1: straight), arc
    static final int[][] PROJECTILES = {
            {91, 21, 16, 21, 12, 0, 172, 124, 0, 60, 16, 64},
            {18, 20, 16, 24, 14, 0, 160, 120, 0, 45, 10, 32},
            {124, 23, 17, 20, 13, 2, 140, 100, 3, 50, 20, 16},
            {99, 18, 15, 22, 15, -3, 120, 120, 0, 40, -1, 0},
    };
    // Spot anims on tiles (SPOTANIM_SPECIFIC): spot anim, tile x, y, height, delay
    static final int[][] TILE_SPOTANIMS = {
            {86, 20, 14, 0, 0},
            {76, 23, 13, 20, 3},
    };
    // Spot anims on entities: NPC index (or -(player slot + 1)), spot anim, frame, height
    static final int[][] ENTITY_SPOTANIMS = {
            {1, 92, 1, 0},
            {-3, 1, 2, 30},
    };

    static Object invokeGlRenderer(String name) throws Exception {
        Method m = GlRenderer.class.getDeclaredMethod(name);
        m.setAccessible(true);
        return m.invoke(null);
    }

    // GlRenderer.init without a canvas: an offscreen (FBO) drawable of the frame size. The client never
    // binds a framebuffer itself, so everything it draws lands there.
    static void initGl(Js5 a8, Js5 a13) throws Exception {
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
        // DisplayMode.setWindowMode, first switch to HD
        SoftwareModel.enableDepthSortMode();
        // client.load / mainLoad, HD parts
        ShadowManager.init();
        ParticleSystem.load();
        Sprites.init(a8);
        Fonts.load(a13, a8);
        Sprites.load(a8);
        LightingManager.initLightGrid();
        MaterialManager.initNoiseTextures();
    }

    // The frame as the software raster holds it (rows top-down, 0xRRGGBB)
    static void readPixels(int[] pixels) {
        GL2 gl = GlRenderer.gl;
        gl.glFinish();
        IntBuffer buf = IntBuffer.allocate(W * H);
        gl.glReadPixels(0, 0, W, H, GL2.GL_BGRA, GL2.GL_UNSIGNED_INT_8_8_8_8_REV, buf);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pixels[y * W + x] = buf.get((H - 1 - y) * W + x) & 0xFFFFFF;
    }

    // client.unload's cache clearing (as rebuildMap does), without the archives this program has not
    // opened: models built under one pass's preferences must not leak into the next
    static void clearCaches() {
        FloTypeList.clear();
        FluTypeList.clear();
        IdkTypeList.clear();
        LocTypeList.clear();
        NpcTypeList.clear();
        ObjTypeList.clear();
        SeqTypeList.clear();
        SpotAnimTypeList.clear();
        VarbitTypeList.clear();
        VarpTypeList.clear();
        BasTypeList.clear();
        LightTypeList.clear();
        PlayerAppearance.clear();
        ShadowModelList.clear();
    }

    static int seqFrames(int seqId) {
        if (seqId == -1) return 0;
        SeqType seq = SeqTypeList.get(seqId);
        return seq.frames == null ? 0 : seq.frames.length;
    }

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

    // InterfaceList.resetToLoginScreen's set-up, with the frame and the sub-interfaces the server opens
    static void setUpFrame(int iface) throws Exception {
        seedMathRandom(iface);
        InterfaceList.topLevelInterface = -1;
        InterfaceList.openInterfaces = new HashTable(8);
        InterfaceList.reset();
        InterfaceList.topLevelInterface = iface;
        InterfaceList.layoutTopLevel(false);
        ScriptRunner.forceRedrawAllRectangles();
        InterfaceList.runOnLoadScripts(iface);
        int[] slots = iface == 548 ? FIXED_SLOTS : RESIZABLE_SLOTS;
        for (int i = 0; i < GAME_SUBS.length; i++) Protocol.openTopLevelInterface(GAME_SUBS[i], iface << 16 | slots[i], 1);
        Protocol.openTopLevelInterface(CHAT, 752 << 16 | CHAT_SLOT, 1);
        fillInventory();
    }

    // One client cycle of the game screen: client.mainUpdate's component triggers (the chat's
    // on-message script among them), then LoginManager's in-game draw up to the menu
    static void drawFrame(int iface, int yaw, int pitch, boolean hd) {
        updateFrame(iface, yaw, pitch);
        renderFrame(hd);
    }

    static void updateFrame(int iface, int yaw, int pitch) {
        client.loop += 3;
        Protocol.sceneDelta = 3;
        Camera.yawTarget = yaw;
        Camera.pitchTarget = pitch;
        InterfaceList.processSubInterface(0, 0, 0, GameShell.canvasWidth, iface, 0, GameShell.canvasHeight);
        InterfaceList.transmitTimer++;
        runHookRequests();
    }

    // LoginManager.processInterface's draw, up to the menu
    static void renderFrame(boolean hd) {
        InterfaceList.updateAnimations(InterfaceList.topLevelInterface);
        ScriptRunner.forceRedrawAllRectangles();
        for (int i = 0; i < InterfaceList.rectangles; i++) {
            if (InterfaceList.rectangleDirty[i]) InterfaceList.rectangleRedraw[i] = true;
            InterfaceList.rectangleDirtySnapshot[i] = InterfaceList.rectangleDirty[i];
            InterfaceList.rectangleDirty[i] = false;
        }
        for (int i = 0; i < 100; i++) InterfaceList.rectangleRedraw[i] = true;
        LoginManager.tooltipComponent = null;
        Cs1ScriptRunner.gameSceneTooltipX = -1;
        InterfaceList.viewportX = -1;
        InterfaceList.mouseOverInventoryInterface = null;
        if (hd) {
            GlRaster.clear();
            ScriptRunner.glSceneNeedsRender = true;
        } else {
            SoftwareRaster.clear();
        }
        InterfaceList.currentRenderLoop = client.loop;
        InterfaceList.rectangles = 0;
        Cs1ScriptRunner.renderTopLevelInterface();
        if (hd) GlRaster.resetClipRegion();
        else SoftwareRaster.resetClip();
    }

    // ---- Protocol: server packets read by Protocol.loop over an in-memory socket ----

    // the bytes the server has sent so far; reads take what has arrived
    static final class ServerStream extends InputStream {
        byte[] data = new byte[0];
        int pos = 0;

        void append(byte[] b) {
            byte[] n = Arrays.copyOf(data, data.length + b.length);
            System.arraycopy(b, 0, n, data.length, b.length);
            data = n;
        }

        @Override public int read() { return pos < data.length ? data[pos++] & 0xFF : -1; }

        @Override public int read(byte[] b, int off, int len) {
            if (pos >= data.length) return -1;
            int n = Math.min(len, data.length - pos);
            System.arraycopy(data, pos, b, off, n);
            pos += n;
            return n;
        }

        boolean broken;  // the stream's "drop": the next available() throws, once

        @Override public int available() throws IOException {
            if (broken) {
                broken = false;
                throw new IOException("dropped");
            }
            return data.length - pos;
        }
    }

    // a socket whose input is a ServerStream (BufferedSocket only takes its streams)
    static final class StreamSocket extends java.net.Socket {
        final ServerStream in;
        StreamSocket(ServerStream in) { this.in = in; }
        @Override public InputStream getInputStream() { return in; }
        @Override public OutputStream getOutputStream() { return new ByteArrayOutputStream(); }
        @Override public void setSoTimeout(int timeout) { }
        @Override public void setTcpNoDelay(boolean on) { }
    }

    static Field socketField(String name) throws Exception {
        Field f = BufferedSocket.class.getDeclaredField(name);
        f.setAccessible(true);
        return f;
    }

    static long strHash(JagString s) {
        if (s == null) return -1L;
        long h = FNV0;
        for (int i = 0; i < s.length(); i++) h = fnv(h, s.charAt(i));
        return h;
    }

    static String str(JagString s) { return s == null ? "null" : s.toString(); }

    static int count(rt4.LinkedList list) {
        int n = 0;
        for (Node node = list.head(); node != null; node = list.next()) n++;
        return n;
    }

    static String inv(int id) {
        StringBuilder b = new StringBuilder();
        for (int slot = 0; slot < 28; slot++) {
            int type = Inv.getItemType(id, slot);
            if (type != -1) b.append(" ").append(slot).append(":").append(type).append("x").append(Inv.getItemCount(id, slot));
        }
        return b.toString();
    }

    // tile, position, queue, angle, animations, facing, last hit, health bar, chat, forced move, slot anims
    static String entity(PathingEntity e) {
        StringBuilder b = new StringBuilder();
        b.append(e.movementQueueX[0]).append(",").append(e.movementQueueY[0]).append(",").append(e.xFine).append(",").append(e.yFine)
                .append(",q").append(e.movementQueueSize).append(",a").append(e.currentAngle).append("/").append(e.targetAngle)
                .append(",s").append(e.seqId).append("/").append(e.movementSeqId).append("/").append(e.spotAnimId)
                .append(",f").append(e.faceEntity).append("/").append(e.faceX).append("/").append(e.faceY)
                .append(",h").append(e.hitDamages[0]).append("/").append(e.hitTypes[0]).append("/").append(e.hitpointsBar)
                .append(",c").append(str(e.chatMessage)).append(",m").append(e.forceMoveDestX).append("/").append(e.forceMoveCyclesToDest);
        int slots = 0;
        if (e.slotAnimations != null) for (SlotAnimation a : e.slotAnimations) if (a != null) slots += a.seqId + 1;
        return b.append(",sl").append(slots).toString();
    }

    static void printProtocolState() {
        long varp = FNV0, varc = FNV0, varcstr = FNV0, stats = FNV0;
        for (int v : VarpDomain.varp) varp = fnv(varp, v);
        for (int v : VarcDomain.varcs) varc = fnv(varc, v);
        for (JagString v : VarcDomain.varcstrs) varcstr = fnv(varcstr, strHash(v));
        for (int i = 0; i < 25; i++) {
            stats = fnv(stats, PlayerSkillXpTable.experience[i]);
            stats = fnv(stats, PlayerSkillXpTable.boostedLevels[i]);
            stats = fnv(stats, PlayerSkillXpTable.baseLevels[i]);
        }
        out.println("  vars varp=" + varp + " varc=" + varc + " varcstr=" + varcstr + " stats=" + stats + " run=" + Player.runEnergy
                + " weight=" + Player.weight + " reboot=" + Player.rebootTimer + " verify=" + Protocol.verifyId);
        StringBuilder chat = new StringBuilder("  chat size=" + Chat.size + " filters=" + Chat.publicFilter + "," + Chat.privateFilter + "," + Chat.tradeFilter);
        for (int i = 0; i < 6; i++)
            chat.append(" [").append(Chat.types[i]).append("|").append(str(Chat.names[i])).append("|").append(str(Chat.clans[i])).append("|").append(str(Chat.messages[i])).append("]");
        out.println(chat);
        out.println("  inv 93" + inv(93) + " 94" + inv(94));
        StringBuilder ui = new StringBuilder("  ui top=" + InterfaceList.topLevelInterface + " walk=" + str(MiniMenu.walkText) + " opt2=" + str(Player.options[1])
                + " minimap=" + MiniMap.state);
        MapMarker marker = MiniMap.hintMapMarkers[0];
        ui.append(" hint=").append(marker == null ? "none" : marker.type + "," + marker.actorTargetId + "," + marker.arrowSpriteId + "," + marker.playerModelId);
        for (int k = 1; k <= 5; k++) {
            Component c = InterfaceList.getComponent(241 << 16 | k);
            ui.append(" 241:").append(k).append("=").append(c.hidden).append(",").append(c.modelType).append(":").append(c.modelId).append(",").append(c.modelSeqId)
                    .append(",").append(c.x).append(",").append(c.y).append(",").append(Integer.toHexString(c.color)).append(",").append(c.modelZoom).append(",").append(str(c.text));
        }
        out.println(ui);
        out.println("  camera type=" + Camera.cameraType + " yaw=" + (int) Camera.yawTarget + " pitch=" + (int) Camera.pitchTarget + " shake="
                + Camera.customCameraActive[1] + "," + Camera.cameraJitter[1]);
        StringBuilder social = new StringBuilder("  social state=" + FriendsList.state + " friends=" + FriendsList.size);
        for (int i = 0; i < FriendsList.size; i++) social.append(" ").append(str(FriendsList.usernames[i])).append("/").append(FriendsList.worlds[i]).append("/").append(FriendsList.ranks[i]).append("/").append(FriendsList.sameGame[i]);
        social.append(" ignores=").append(IgnoreList.size);
        for (int i = 0; i < IgnoreList.size; i++) social.append(" ").append(str(IgnoreList.usernames[i]));
        social.append(" clan=").append(str(ClanChat.name)).append("/").append(str(ClanChat.owner)).append("/").append(ClanChat.size);
        for (int i = 0; i < ClanChat.size; i++) social.append(" ").append(str(ClanChat.members[i].username)).append("/").append(ClanChat.members[i].world).append("/").append(ClanChat.members[i].rank);
        social.append(" ge0=").append(StockMarketManager.offers[0] != null);
        out.println(social);
        StringBuilder world = new StringBuilder("  world proj=" + count(SceneGraph.projectiles) + " spot=" + count(SceneGraph.spotanims) + " locreq=" + count(ChangeLocRequest.queue));
        for (int x = 16; x < 24; x++) {
            for (int y = 16; y < 24; y++) {
                rt4.LinkedList stack = SceneGraph.objStacks[Player.plane][x][y];
                if (stack == null) continue;
                world.append(" obj@").append(x).append(",").append(y);
                for (Node node = stack.head(); node != null; node = stack.next()) world.append(":").append(((ObjStackNode) node).value.type).append("x").append(((ObjStackNode) node).value.amount);
            }
        }
        // (after LOGOUT every slot is empty)
        world.append(" npc1=").append(NpcList.npcs[1] == null ? "-" : "" + NpcList.npcs[1].seqId).append(" npc2=")
                .append(NpcList.npcs[2] == null ? "-" : "" + NpcList.npcs[2].spotAnimId).append(" p1=")
                .append(PlayerList.players[1] == null ? "-" : "" + PlayerList.players[1].spotAnimId)
                .append(" self=").append(PlayerList.self.movementQueueX[0]).append(",").append(PlayerList.self.movementQueueY[0]).append(",").append(Player.plane);
        out.println(world);
        StringBuilder players = new StringBuilder("  players size=" + PlayerList.size);
        for (int i = -1; i < PlayerList.size; i++) {
            int id = i < 0 ? 2047 : PlayerList.ids[i];
            Player p = i < 0 ? PlayerList.self : PlayerList.players[id];
            players.append(" ").append(id).append(":").append(str(p.username)).append(",").append(p.appearance == null ? 0 : p.appearance.getAppearanceHash())
                    .append(",").append(entity(p));
        }
        out.println(players);
        StringBuilder npcs = new StringBuilder("  npcs size=" + NpcList.size);
        for (int i = 0; i < NpcList.size; i++) {
            Npc n = NpcList.npcs[NpcList.ids[i]];
            npcs.append(" ").append(NpcList.ids[i]).append(":").append(n.type.id).append(",").append(entity(n));
        }
        out.println(npcs);
    }

    // The server's packets from tests/data/protocol530.txt (tools/java-oracle/protocol-stream.py), one cycle
    // at a time: each cycle's packets arrive, Protocol.loop reads and applies them (and sends the
    // client's own packets), then the screen is drawn
    // A SignLink with no thread and no files (its constructor opens the cache and starts the thread)
    @SuppressWarnings({"deprecation", "removal"})
    static SignLink newSignLink() throws Exception {
        Field theUnsafe = sun.misc.Unsafe.class.getDeclaredField("theUnsafe");
        theUnsafe.setAccessible(true);
        return (SignLink) ((sun.misc.Unsafe) theUnsafe.get(null)).allocateInstance(SignLink.class);
    }

    // Every socket the client has made, in order, so each cycle prints what they sent. A socket's
    // writer thread request (2) holds the socket.
    static final List<BufferedSocket> sockets = new ArrayList<>();

    static Field queueField(String name) throws Exception {
        Field f = SignLink.class.getDeclaredField(name);
        f.setAccessible(true);
        return f;
    }

    // The stand-in SignLink's own thread refuses each writer thread request (2) as soon as it is
    // queued, as BufferedSocket.close waits for the answer. The caller holds the SignLink's lock.
    static void refuseThreads(SignLink signLink) throws Exception {
        Field head = queueField("requestQueueHead"), tail = queueField("requestQueueTail");
        PrivilegedRequest prev = null;
        for (PrivilegedRequest r = (PrivilegedRequest) head.get(signLink); r != null; r = r.next) {
            if (r.type != 2) {
                prev = r;
                continue;
            }
            if (prev == null) head.set(signLink, r.next);
            else prev.next = r.next;
            if (tail.get(signLink) == r) tail.set(signLink, prev);
            sockets.add((BufferedSocket) r.objectArg);
            r.status = 2;
        }
    }

    static volatile boolean stopRefuser;

    // The stand-in SignLink (the stream's "signlink" directive) answers the requests queued since the
    // last cycle, as its thread would: a socket on the server stream; reverse DNS "oracle.example"; a
    // URL opened, or failed when it ends in "fail" (the result is the exception); anything else
    // refused (status 2)
    static String answerRequests(SignLink signLink, ServerStream stream) throws Exception {
        Field head = queueField("requestQueueHead"), tail = queueField("requestQueueTail");
        PrivilegedRequest r;
        synchronized (signLink) {
            refuseThreads(signLink);
            r = (PrivilegedRequest) head.get(signLink);
            head.set(signLink, null);
            tail.set(signLink, null);
        }
        StringBuilder b = new StringBuilder();
        for (; r != null; r = r.next) {
            Object o = r.objectArg;
            String arg = o instanceof String ? (String) o : o instanceof Object[] && ((Object[]) o)[1] instanceof String ? (String) ((Object[]) o)[1] : "-";
            b.append(" ").append(r.type).append(":").append(r.intArg1).append(":").append(r.intArg2).append(":").append(arg);
            if (r.type == 1) {
                r.result = new StreamSocket(stream);
                r.status = 1;
            } else if (r.type == 3) {
                r.result = "oracle.example";
                r.status = 1;
            } else if (r.type == 16) {
                r.result = arg.endsWith("fail") ? new Exception() : null;
                r.status = 1;
            } else {
                r.status = 2;
            }
        }
        return b.length() == 0 ? " none" : b.toString();
    }

    static void runProtocol(boolean hd, File images, int[] pixels) throws Exception {
        File streamFile = new File(cacheDir.getAbsoluteFile().getParentFile().getParentFile(), "tests/data/protocol530.txt");
        List<String> lines = Files.readAllLines(streamFile.toPath(), StandardCharsets.ISO_8859_1);
        setUpFrame(548);
        ServerStream stream = new ServerStream();
        // (kept here too: LOGOUT closes the socket and drops Protocol.socket)
        BufferedSocket socket = new BufferedSocket(new StreamSocket(stream), null);
        Protocol.socket = socket;
        sockets.clear();
        sockets.add(socket);
        // a writer thread that never runs: BufferedSocket.write only queues the bytes
        Constructor<PrivilegedRequest> request = PrivilegedRequest.class.getDeclaredConstructor();
        request.setAccessible(true);
        PrivilegedRequest writer = request.newInstance();
        writer.status = 2;  // failed, so closing the socket (LOGOUT, the end of the run) does not wait for it
        socketField("thread").set(socket, writer);
        Field ring = socketField("buffer"), readPointer = socketField("readPointer"), writePointer = socketField("writePointer");
        Field leapMillis = MonotonicClock.class.getDeclaredField("leapMillis");
        leapMillis.setAccessible(true);
        Protocol.inboundBuffer.setKey(new int[]{61, 72, 83, 94});
        Protocol.inboundBuffer.offset = 0;
        Protocol.opcode = -1;
        Protocol.outboundBuffer.offset = 0;
        MouseRecorder.instance = new MouseRecorder();
        // the sound effects mixer as client.mainLoad sets it up, without an audio device
        AudioChannel.sampleRate = 22050;
        client.soundStream = new MixerPcmStream();
        client.resampler = new PcmResampler(GlobalConfig.AUDIO_SAMPLE_RATE, AudioChannel.sampleRate);
        // and the music player (MidiPlayer over a MidiPcmStream)
        client.musicStream = new MidiPcmStream();
        client.musicStream.init();
        MidiPlayer.init(client.musicStream, client.js5Archive15, client.js5Archive14, client.js5Archive4);
        // a canvas that is never shown: Fonts.drawTextOnScreen (the loading message) draws through it
        GameShell.canvas = new java.awt.Canvas();
        // client.mainLoad's chat codec (public chat is Huffman coded)
        WordPack.init(new HuffmanCodec(client.js5Archive10.fetchFile(JagString.EMPTY, client.HUFFMAN_GROUP)));
        QuickChatPhraseTypeList.init(client.js5Archive25, client.js5Archive24, new Js5QuickChatCommandDecoder());
        // GameShell.run's frame timer, which rebuildMap resets
        GameShell.timer = rt4.Timer.create();
        // a JS5 connection that is down (client.js5NetQueue is never null in the client), and the
        // title song client.mainLoad looks up: LOGOUT returns to the title screen and plays it
        client.js5NetQueue = new Js5NetQueue();
        // the login's session reset (client.java's varc loop): -1 is "unset" to the scripts, and the
        // chatbox's key script takes typing only while varc 130 is -1
        for (int i = 0; i < VarcDomain.varcs.length; i++) VarcDomain.varcs[i] = -1;
        MusicPlayer.titleSong = client.js5Archive6.getGroupId(client.TITLE_SONG);
        client.gameState = 30;
        int c = -1;
        String label = null;
        String[] loginAs = null;
        int[] mouseAt = null;
        byte[] typed = null;
        ByteArrayOutputStream pending = new ByteArrayOutputStream();
        boolean installSignLink = false;
        boolean drop = false;
        int stall = 0;
        int listen = 0;
        String listened = null;
        boolean fetchWorlds = false;
        int fetched = 0;
        SignLink signLink = null;
        Thread refuser = null;
        String answered = null;
        String osName = SignLink.osName;
        for (int li = 0; li <= lines.size(); li++) {
            String line = li < lines.size() ? lines.get(li) : "cycle";
            if (line.startsWith("#")) continue;
            String[] parts = line.split(" ");
            if (parts[0].equals("packet")) {
                int opcode = Integer.parseInt(parts[1]);
                byte[] payload = parts.length > 2 ? hex(parts[2]) : new byte[0];
                int length = Protocol.PACKET_LENGTHS[opcode];
                pending.write(opcode);
                if (length == -1) pending.write(payload.length);
                else if (length == -2) {
                    pending.write(payload.length >> 8);
                    pending.write(payload.length);
                } else if (length != payload.length) out.println("  packet " + opcode + " has " + payload.length + " bytes, the client reads " + length);
                pending.write(payload);
                continue;
            }
            if (parts[0].equals("raw")) {
                pending.write(hex(parts[1]));
                continue;
            }
            if (parts[0].equals("login")) {
                loginAs = parts;
                continue;
            }
            if (parts[0].equals("type")) {
                typed = hex(parts[1]);
                continue;
            }
            if (parts[0].equals("worldlist")) {
                fetchWorlds = true;
                continue;
            }
            if (parts[0].equals("drop")) {
                drop = true;
                continue;
            }
            if (parts[0].equals("listen")) {
                listen = Integer.parseInt(parts[1]);
                continue;
            }
            if (parts[0].equals("stall")) {
                stall = Integer.parseInt(parts[1]);
                continue;
            }
            if (parts[0].equals("signlink")) {
                installSignLink = true;
                continue;
            }
            if (parts[0].equals("mouse")) {
                mouseAt = new int[]{Integer.parseInt(parts[1]), Integer.parseInt(parts[2]), Integer.parseInt(parts[3]), Integer.parseInt(parts[4]), Integer.parseInt(parts[5])};
                continue;
            }
            if (c >= 0) {
                // the cycle so far is complete: deliver it, run Protocol.loop and draw
                stream.append(pending.toByteArray());
                int before = stream.available();
                String result = "ok";
                // a second passes between cycles, whatever the clients' speed: the 500 ms that
                // DelayedStateChange holds a CLIENT_SETVARC back always ends before the next cycle
                leapMillis.setLong(null, leapMillis.getLong(null) + 1000L);
                if (installSignLink) {
                    // (URL_OPEN asks the SignLink to open the URL only on Windows)
                    GameShell.signLink = signLink = newSignLink();
                    SignLink.osName = "windows";
                    installSignLink = false;
                    stopRefuser = false;
                    SignLink sl = signLink;
                    refuser = new Thread(() -> {
                        synchronized (sl) {
                            try {
                                while (!stopRefuser) {
                                    refuseThreads(sl);
                                    sl.wait();
                                }
                            } catch (Exception e) {
                                throw new RuntimeException(e);
                            }
                        }
                    });
                    refuser.setDaemon(true);
                    refuser.start();
                }
                if (signLink != null) answered = answerRequests(signLink, stream);
                stream.broken = drop;
                drop = false;
                try {
                    // client.mainLoop: a map the server asked for (game state 25) is built before the packets are read
                    client.loop++;
                    if (listen > 0) {
                        // (listen: the audio thread mixes this much before the cycle)
                        long heard = FNV0;
                        int[] chunk = new int[441];
                        for (int k = 0; k < listen; k++) {
                            client.soundStream.read(new int[441], 0, 441);
                            client.musicStream.read(chunk = new int[441], 0, 441);
                            for (int v : chunk) heard = fnv(heard, v);
                        }
                        listened = "  listen " + listen + " music=" + heard + " playing=" + MidiPlayer.isPlaying() + " state=" + MidiPlayer.state + " jingle=" + MidiPlayer.jingle + " song=" + MusicPlayer.groupId;
                        listen = 0;
                    }
                    MidiPlayer.loop();
                    if (loginAs != null) {
                        String[] as = loginAs;
                        loginAs = null;  // (once, even if startLogin throws)
                        login(as[1], as[2], as.length > 3 && as[3].equals("hop"));
                    }
                    if (typed != null) {
                        // Keyboard.keyTyped for each character, Keyboard.keyPressed's typed entry for Enter
                        for (byte b : typed) {
                            Keyboard.typedCodeQueue[Keyboard.typedQueueWriterIndex] = b == '\n' ? Keyboard.KEY_ENTER : -1;
                            Keyboard.typedCharQueue[Keyboard.typedQueueWriterIndex] = b == '\n' ? -1 : b & 0xFF;
                            Keyboard.typedQueueWriterIndex = Keyboard.typedQueueWriterIndex + 1 & 0x7F;
                        }
                        typed = null;
                    }
                    // client.mainLoop: the keys typed since the last cycle become readable
                    Keyboard.loop();
                    if (mouseAt != null) {
                        // the mouse as Mouse.loop leaves it for this cycle (and where the frame's
                        // menu is built); the click time is the cycle's second
                        Mouse.lastMouseX = ScriptRunner.interfaceMouseX = mouseAt[0];
                        Mouse.lastMouseY = ScriptRunner.interfaceMouseY = mouseAt[1];
                        Mouse.pressedButton = mouseAt[2];
                        Keyboard.pressedKeys[Keyboard.KEY_CTRL] = (mouseAt[4] & 1) != 0;
                        Keyboard.pressedKeys[Keyboard.KEY_SHIFT] = (mouseAt[4] & 2) != 0;
                        if (mouseAt[3] != 0) {
                            Mouse.clickButton = 1;
                            Mouse.clickX = mouseAt[0];
                            Mouse.clickY = mouseAt[1];
                            Mouse.clickTime = 1000L * c;
                        }
                        mouseAt = null;
                    }
                    // (28: in HD the login screen's own map, after a logout)
                    if (client.gameState == 25 || client.gameState == 28) LoginManager.rebuildMap();
                    // client.mainLoop on the login screen (its mainUpdate and the account creation
                    // and auto-login steps are left out: they only run the login screen's interface)
                    if (client.gameState == 10) {
                        // the world switcher's script op, polled each cycle
                        if (fetchWorlds) fetched = WorldList.fetch();
                        LoginManager.loopAuto();
                        LoginManager.loop();
                        // (stall: as many more cycles of the main loop with nothing new)
                        for (int k = 0; k < stall; k++) {
                            LoginManager.loopAuto();
                            LoginManager.loop();
                        }
                    }
                    if (client.gameState == 30) Protocol.loop();
                    else if (client.gameState == 40) {
                        // client.mainLoop while the connection is lost: log in again
                        LoginManager.loop();
                        if (LoginManager.reply != -3) {
                            if (LoginManager.reply == 15) LoginManager.reconnect();
                            else if (LoginManager.reply != 2) LoginManager.processLogout();
                        }
                    }
                    // client.mainRedraw starts a song once its instruments are in; each call resolves
                    // a few more of them, and the client redraws many times a tick, so call it until
                    // the song starts (at most 100 times, as test_sound does)
                    for (int k = 0; k < 100 && MidiPlayer.state == 2; k++) if (MidiPlayer.tryStartLoadedSong()) break;
                } catch (Throwable t) {
                    result = t.getClass().getSimpleName();
                }
                Mouse.clickButton = 0;  // a click lasts one cycle
                int read = before - stream.available();
                StringBuilder sent = new StringBuilder();
                List<BufferedSocket> all;
                if (signLink != null) {
                    synchronized (signLink) {
                        all = new ArrayList<>(sockets);
                    }
                } else {
                    all = new ArrayList<>(sockets);
                }
                for (BufferedSocket sk : all) {
                    byte[] buf = (byte[]) ring.get(sk);
                    int rp = readPointer.getInt(sk), wp = writePointer.getInt(sk);
                    if (buf != null) for (; rp != wp; rp = (rp + 1) % 5000) sent.append(String.format("%02x", buf[rp] & 0xFF));
                    readPointer.setInt(sk, wp);
                }
                try {
                    // (client.mainRedraw draws the interfaces only when one is open: none is
                    // between a login and the server's first IF_OPENTOP)
                    if (InterfaceList.topLevelInterface != -1) renderFrame(hd);
                } catch (Throwable t) {
                    result += "/" + t.getClass().getSimpleName();
                }
                long h = hashPixels(hd, pixels);
                // one cycle (20 ms) of the mixed sound effects
                int[] samples = new int[441];
                client.soundStream.read(samples, 0, samples.length);
                long audio = FNV0;
                for (int v : samples) audio = fnv(audio, v);
                client.musicStream.read(samples = new int[441], 0, samples.length);
                long music = FNV0;
                for (int v : samples) music = fnv(music, v);
                out.println("cycle " + c + " " + label + " " + result + " read=" + read + " left=" + stream.available() + " sent=" + sent + " audio=" + audio + " music=" + music
                        + " pixels=" + h);
                if (listened != null) {
                    // (then: after the cycle's Protocol.loop)
                    out.println(listened + " then playing=" + MidiPlayer.isPlaying() + " state=" + MidiPlayer.state + " jingle=" + MidiPlayer.jingle);
                    listened = null;
                }
                if (stall > 0) {
                    out.println("  stall " + stall + " loops=" + LoginManager.loops + " errors=" + LoginManager.errors + " port=" + client.port + " hop=" + LoginManager.hopLoops + "," + LoginManager.hopErrors + "," + client.worldListPort);
                    stall = 0;
                }
                out.println("  login state=" + client.gameState + " step=" + LoginManager.step + " reply=" + LoginManager.reply + " staff=" + LoginManager.staffModLevel
                        + " self=" + PlayerList.selfId + " member=" + LoginManager.playerMember + "," + LoginManager.mapMembers + " name=" + Player.name37
                        + " hop=" + LoginManager.hopTime + " disallow=" + LoginManager.disallowResult);
                // the drag: the component and the slot under the mouse (MiniMenu.clickedInventoryIndex;
                // the slot picked up is InterfaceList.mouseOverInventoryObjectIndex, the deob swapped
                // the names), then the first and sixth objects of the inventory component (149:0)
                Component dragged = InterfaceList.clickedInventoryComponent;
                Component inv = InterfaceList.getComponent(149 << 16);
                out.println("  drag " + (dragged == null ? "-" : dragged.id + ":" + MiniMenu.clickedInventoryIndex + "," + InterfaceList.clickedInventoryComponentCycle
                        + "," + InterfaceList.draggingClickedInventoryObject) + " over=" + (InterfaceList.mouseOverInventoryInterface == null ? -1 : InterfaceList.mouseOverInventoryInterface.id)
                        + ":" + InterfaceList.mouseOverInventoryObjectIndex + " objs=" + (inv == null || inv.objTypes == null ? "-" : inv.objTypes[0] + "," + inv.objTypes[5])
                        + " cheat=" + SeqType.applyTweening + "," + Cheat.shiftClick + "," + Cheat.qaOpTest + "," + PathFinder.collisionMaps[0].flags[50][50]);
                printProtocolState();
                if (signLink != null) {
                    PrivilegedRequest lastLog = Player.lastLogAddress, openUrl = Protocol.openUrlRequest;
                    out.println("  signlink answered=" + answered + " lastlog=" + (lastLog == null ? "-" : lastLog.intArg2 + "/" + lastLog.status + "/" + lastLog.result)
                            + " settings=" + str(client.settings) + " url=" + str(ScriptRunner.url) + " newtab=" + Protocol.newTab + " openurl="
                            + (openUrl == null ? "-" : openUrl.type + "/" + openUrl.status) + " checks=" + count(ReflectionCheck.queue));
                }
                if (fetchWorlds) {
                    StringBuilder w = new StringBuilder("  worldlist fetch=" + fetched + " step=" + WorldList.step + " loaded=" + WorldList.loaded);
                    if (WorldList.loaded) {
                        w.append(" ids=").append(WorldList.minId).append("-").append(WorldList.maxId).append(" checksum=").append(WorldList.checksum);
                        for (World world : WorldList.sorted)
                            w.append(" ").append(world.id).append(":").append(str(world.hostname)).append(":").append(str(world.activity)).append(":")
                                    .append(world.players).append(":").append(world.flags);
                    }
                    out.println(w);
                    fetchWorlds = false;
                }
                if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + "protocol-" + c + ".ppm"), pixels);
            }
            c++;
            label = parts.length > 1 ? parts[1] : "end";
            pending.reset();
        }
        Protocol.socket = null;
        if (signLink != null) {
            synchronized (signLink) {
                stopRefuser = true;
                signLink.notifyAll();
            }
            refuser.join();
        }
        sockets.clear();
        GameShell.signLink = null;
        SignLink.osName = osName;
        client.gameState = 10;
        Cheat.qaOpTest = false;  // typed in the cheat cycles; no command turns it off
    }

    // A login: LoginManager.startLogin with what the applet would have set. LoginManager.loop then
    // opens the socket through the stand-in SignLink, which answers in the next cycle.
    // With hop, no world is chosen: LoginManager.loopAuto asks the world list server first.
    static void login(String user, String password, boolean hop) throws Exception {
        seedMathRandom(532L);  // the login keys and resetGameSessionState's camera drift
        client.advertSuppressed = true;  // step 8 would call the browser (ZAP/UNZAP) through the SignLink
        Player.worldId = hop ? -1 : 1;
        client.settings = JagString.parse("oracle");  // the applet's "settings" parameter
        // the game ports as client.init sets them for a live world (the stand-in ignores the port;
        // a login that times out switches to the other)
        client.defaultPort = 43594;
        client.alternatePort = 443;
        client.port = client.defaultPort;
        client.worldListDefaultPort = 43594;
        client.worldListAlternatePort = 443;
        client.worldListPort = client.worldListDefaultPort;
        LoginManager.startLogin(JagString.parse(user), JagString.parse(password), 0);
    }

    static byte[] hex(String s) {
        byte[] b = new byte[s.length() / 2];
        for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(i * 2, i * 2 + 2), 16);
        return b;
    }

    static long hashPixels(boolean hd, int[] pixels) {
        if (hd) readPixels(pixels);
        long h = FNV0;
        for (int p : pixels) h = fnv(h, p);
        return h;
    }

    // The game screen: the frame interface drawn as the client's game loop draws it, the camera
    // following the local player; then the mini menu at each probe point
    static void runGame(String name, boolean hd, File images, int[] pixels) throws Exception {
        // SceneGraph.checkPlaneChange: the minimap of the plane, then the roofs
        seedMathRandom(531L);
        boolean minimap = MiniMap.renderMap(Player.plane);
        if (minimap) LightingManager.minimapRenderedPlane = Player.plane;
        ScriptRunner.updateRoofRemovalMode();
        out.println("minimap " + minimap + " locs=" + MiniMap.locs);
        Camera.cameraType = 1;
        Camera.cameraX = PlayerList.self.xFine;
        Camera.cameraY = PlayerList.self.yFine;
        ScriptRunner.loadingScene = false;
        setOverheads();
        Chat.size = 0;
        for (String[] line : CHAT_LINES) Chat.add(JagString.parse(line[0]), Integer.parseInt(line[1]), JagString.parse(line[2]));
        MiniMenu.walkText = LocalizedText.WALKHERE; // client's login reset
        for (Object[] option : PLAYER_OPTIONS) {
            int slot = (Integer) option[0];
            Player.options[slot - 1] = JagString.parse((String) option[2]);
            Player.cursors[slot - 1] = -1;
            Player.secondaryOptions[slot - 1] = (Integer) option[1] == 0;
        }
        LoginManager.menuFillColor = STYLED_MENU[0];
        LoginManager.menuFillTransparency = STYLED_MENU[1];
        LoginManager.menuHighlightColor = STYLED_MENU[2];
        LoginManager.menuHighlightTransparency = STYLED_MENU[3];
        LoginManager.menuHeaderFillSpriteId = STYLED_MENU[4];
        LoginManager.menuHeaderEdgeSpriteId = STYLED_MENU[5];
        LoginManager.menuBottomFillSpriteId = STYLED_MENU[6];
        LoginManager.menuSideFillSpriteId = STYLED_MENU[7];
        LoginManager.menuBottomEdgeSpriteId = STYLED_MENU[8];
        LoginManager.menuTextColor = STYLED_MENU[9];
        LoginManager.menuHighlightTextColor = STYLED_MENU[10];
        // the outbound cipher as login keys it, with a fixed seed
        Protocol.outboundBuffer.setKey(new int[]{11, 22, 33, 44});
        Protocol.outboundBuffer.offset = 0;
        ScriptRunner.interfaceMouseX = -1;
        ScriptRunner.interfaceMouseY = -1;
        int iface = -1;
        for (int v = 0; v < GAME_VIEWS.length; v++) {
            int[] view = GAME_VIEWS[v];
            String result = "ok";
            try {
                if (view[0] != iface) {
                    iface = view[0];
                    setUpFrame(iface);
                }
                drawFrame(iface, view[1], view[2], hd);
            } catch (Throwable t) {
                result = t.getClass().getSimpleName();
            }
            long h = hashPixels(hd, pixels);
            out.println("game " + v + " interface=" + view[0] + " yaw=" + view[1] + " pitch=" + view[2] + " " + result
                    + " cam=" + Camera.renderX + "," + Camera.renderY + "," + Camera.renderZ + " pixels=" + h);
            if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + "game-" + name + "-" + v + ".ppm"), pixels);
        }
        // The mini menu: the mouse at each probe point, the entries that picking and the components
        // add (with the tooltip drawn), then the menu opened as a click opens it and drawn
        for (int p = 0; p < MENU_PROBES.length; p++) {
            int[] probe = MENU_PROBES[p];
            String result = "ok";
            try {
                if (probe[0] != iface) {
                    iface = probe[0];
                    setUpFrame(iface);
                }
                Cs1ScriptRunner.isMenuOpen = false;
                InterfaceList.useStyledMenu = probe[5] != 0;
                // LoginManager.processInterface
                ScriptRunner.interfaceMouseX = probe[3];
                ScriptRunner.interfaceMouseY = probe[4];
                MiniMenu.size = 1;
                MiniMenu.ops[0] = LocalizedText.CANCEL;
                MiniMenu.opBases[0] = JagString.EMPTY;
                MiniMenu.actions[0] = 1005;
                MiniMenu.cursors[0] = MiniMenu.defaultCursorId;
                drawFrame(iface, probe[1], probe[2], hd);
                MiniMenu.sort();
                if (LoginManager.tooltipComponent != null) {
                    MiniMenu.renderTooltip(LoginManager.tooltipComponent, Cs1ScriptRunner.tooltipRenderY, Cs1ScriptRunner.tooltipRenderX);
                } else if (Cs1ScriptRunner.gameSceneTooltipX != -1) {
                    MiniMenu.renderTooltip(null, InterfaceList.viewportX, Cs1ScriptRunner.gameSceneTooltipX);
                }
            } catch (Throwable t) {
                result = t.getClass().getSimpleName();
            }
            long h = hashPixels(hd, pixels);
            out.println("menu " + p + " interface=" + probe[0] + " mouse=" + probe[3] + "," + probe[4] + " " + result + " picked="
                    + MiniMenu.pickResultCount + " size=" + MiniMenu.size + " pixels=" + h);
            if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + "menu-" + name + "-" + p + ".ppm"), pixels);
            for (int i = 0; i < MiniMenu.size; i++) {
                out.println("  " + i + " " + MiniMenu.getOp(i) + " action=" + MiniMenu.actions[i] + " cursor=" + MiniMenu.cursors[i]
                        + " key=" + MiniMenu.keys[i] + " args=" + MiniMenu.intArgs1[i] + "," + MiniMenu.intArgs2[i]);
            }
            result = "ok";
            try {
                // a click where the mouse is (ScriptRunner.layoutMiniMenu opens the menu)
                Mouse.clickX = probe[3];
                Mouse.clickY = probe[4];
                MiniMenu.clickProcessingState = 0;
                ScriptRunner.layoutMiniMenu();
                // the mouse moved onto the top entry, which the menu highlights
                Mouse.lastMouseX = InterfaceList.menuX + 10;
                Mouse.lastMouseY = InterfaceList.menuY + 31;
                drawFrame(iface, probe[1], probe[2], hd);
                MiniMenu.sort();
                if (Cs1ScriptRunner.isMenuOpen) {
                    if (InterfaceList.useStyledMenu) MiniMenu.drawB();
                    else MiniMenu.drawA();
                }
            } catch (Throwable t) {
                result = t.getClass().getSimpleName();
            }
            h = hashPixels(hd, pixels);
            out.println("menu " + p + " open=" + Cs1ScriptRunner.isMenuOpen + " styled=" + InterfaceList.useStyledMenu + " " + result
                    + " at=" + InterfaceList.menuX + "," + InterfaceList.menuY + " " + InterfaceList.menuWidth + "x" + InterfaceList.menuHeight
                    + " pixels=" + h);
            if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + "menu-" + name + "-" + p + "-open.ppm"), pixels);
            Cs1ScriptRunner.isMenuOpen = false;
            InterfaceList.useStyledMenu = false;
            // every entry chosen in turn (MiniMenu.doAction), top first: the packets it sends
            for (int i = MiniMenu.size - 1; i >= 1; i--) {
                result = "ok";
                try {
                    MiniMenu.doAction(i);
                } catch (Throwable t) {
                    result = t.getClass().getSimpleName();
                }
                StringBuilder bytes = new StringBuilder();
                for (int b = 0; b < Protocol.outboundBuffer.offset; b++) bytes.append(String.format("%02x", Protocol.outboundBuffer.data[b] & 0xFF));
                Protocol.outboundBuffer.offset = 0;
                out.println("  do " + i + " " + result + " sent=" + bytes + " cross=" + Cross.type + "," + Cross.x + "," + Cross.y
                        + " target=" + MiniMenu.itemTargetMode + "," + MiniMenu.isTargeting);
            }
            MiniMenu.itemTargetMode = 0;
            MiniMenu.isTargeting = false;
            // a left click at the probe point (Protocol.processDefaultAction, menu closed): the top
            // entry through MiniMenu.processClick, or an inventory object picked up to drag
            result = "ok";
            try {
                Mouse.clickButton = 1;
                Mouse.clickX = probe[3];
                Mouse.clickY = probe[4];
                Protocol.processDefaultAction();
            } catch (Throwable t) {
                result = t.getClass().getSimpleName();
            }
            StringBuilder bytes = new StringBuilder();
            for (int b = 0; b < Protocol.outboundBuffer.offset; b++) bytes.append(String.format("%02x", Protocol.outboundBuffer.data[b] & 0xFF));
            Protocol.outboundBuffer.offset = 0;
            out.println("  click " + result + " sent=" + bytes + " state=" + MiniMenu.clickProcessingState + " open=" + Cs1ScriptRunner.isMenuOpen
                    + " drag=" + (InterfaceList.clickedInventoryComponent == null ? -1 : InterfaceList.clickedInventoryComponent.id) + ","
                    + InterfaceList.mouseOverInventoryObjectIndex + " target=" + MiniMenu.itemTargetMode + "," + MiniMenu.isTargeting);
            Mouse.clickButton = 0;
            MiniMenu.clickProcessingState = 0;
            Cs1ScriptRunner.isMenuOpen = false;
            InterfaceList.clickedInventoryComponent = null;
            if (probe[6] == 0) {
                MiniMenu.itemTargetMode = 0;
                MiniMenu.isTargeting = false;
            }
        }
        if (name.equals("lumbridge")) {
            runProtocol(hd, images, pixels);
            runWorldMap(hd, images, pixels);
        }
    }

    // ---- The world map (interface 755): the map loads in steps as the client draws it, then is
    // dragged, zoomed and panned ----

    // A component's position on screen: its own plus its layers', less their scroll
    static int[] screenPosition(Component c) {
        int x = 0, y = 0;
        for (; c != null; c = c.overlayer == -1 ? null : InterfaceList.getComponent(c.overlayer)) {
            x += c.x;
            y += c.y;
            if (c.overlayer != -1) {
                Component parent = InterfaceList.getComponent(c.overlayer);
                x -= parent.scrollX;
                y -= parent.scrollY;
            }
        }
        return new int[]{x, y};
    }

    @SuppressWarnings({"deprecation", "removal"})
    static void setStaticInt(Class<?> owner, String name, int value) throws Exception {
        Field theUnsafe = sun.misc.Unsafe.class.getDeclaredField("theUnsafe");
        theUnsafe.setAccessible(true);
        sun.misc.Unsafe unsafe = (sun.misc.Unsafe) theUnsafe.get(null);
        Field f = owner.getDeclaredField(name);
        unsafe.putInt(unsafe.staticFieldBase(f), unsafe.staticFieldOffset(f), value);
    }

    static int countNodes(rt4.LinkedList list) {
        int n = 0;
        for (Node node = list.head(); node != null; node = list.next()) n++;
        return n;
    }

    static Component worldMapComponent(int clientCode) {
        for (Component c : InterfaceList.components[WORLD_MAP]) if (c != null && c.clientCode == clientCode) return c;
        return null;
    }

    static final int WORLD_MAP = 755;

    // One cycle: the mouse, the components (dragging the map or clicking the overview), Protocol.loop's
    // zoom and scroll, then the draw
    static void worldMapFrame(String label, int mouseX, int mouseY, int pressed, int click, boolean hd, File images, int[] pixels) throws IOException {
        String result = "ok";
        try {
            Mouse.lastMouseX = ScriptRunner.interfaceMouseX = mouseX;
            Mouse.lastMouseY = ScriptRunner.interfaceMouseY = mouseY;
            Mouse.pressedButton = pressed;
            Mouse.clickButton = click;
            Mouse.clickX = mouseX;
            Mouse.clickY = mouseY;
            updateFrame(WORLD_MAP, 0, 0);
            if (WorldMap.component != null) WorldMap.updateZoomAndScroll();
            renderFrame(hd);
        } catch (Throwable t) {
            result = t.getClass().getSimpleName();
        }
        Mouse.clickButton = 0;  // a click lasts one cycle
        long h = hashPixels(hd, pixels);
        out.println("worldmap " + label + " " + result + " load=" + WorldMap.loadPercentage + " zoom=" + (int) (WorldMap.zoom * 1000.0F) + "," + (int) (WorldMap.targetZoom * 1000.0F)
                + " view=" + WorldMap.viewX + "," + WorldMap.viewY + " pan=" + WorldMap.panTargetX + "," + WorldMap.panTargetY
                + " viewport=" + Cs1ScriptRunner.worldMapViewportX + "," + Cs1ScriptRunner.worldMapViewportY + "," + WorldMap.viewportWidth + "x" + WorldMap.viewportHeight
                + " drag=" + InterfaceList.worldMapDragState + " pulse=" + WorldMap.highlightPulseCount + "," + Cs1ScriptRunner.mapHighlightPulseCounter + " pixels=" + h);
        if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + "worldmap-" + label + ".ppm"), pixels);
    }

    static void runWorldMap(boolean hd, File images, int[] pixels) throws Exception {
        seedMathRandom(WORLD_MAP);
        // WorldMap's static initializer tints the map by two random amounts, drawn in Java before any
        // seed (initAllClasses): draw them again as it does, from the seeded random, and store them
        // (the fields are final: only Unsafe writes them)
        setStaticInt(WorldMap.class, "randomLightOffset", (int) (Math.random() * 33.0D) - 16);
        setStaticInt(WorldMap.class, "randomHueOffset", (int) (Math.random() * 17.0D) - 8);
        // (then WorldMap.load starts the view near the player, give or take 5)
        // let go of the keys the protocol's last cycles held: a ctrl-click on the map is a staff teleport
        Keyboard.pressedKeys[Keyboard.KEY_CTRL] = false;
        Keyboard.pressedKeys[Keyboard.KEY_SHIFT] = false;
        InterfaceList.topLevelInterface = -1;
        InterfaceList.openInterfaces = new HashTable(8);
        InterfaceList.reset();
        InterfaceList.topLevelInterface = WORLD_MAP;
        InterfaceList.layoutTopLevel(false);
        ScriptRunner.forceRedrawAllRectangles();
        InterfaceList.runOnLoadScripts(WORLD_MAP);
        // client.mainLoad's map list, and the script op (5205) that picks the surface map
        MapList.init(Sprites.mapfunctions, client.js5Archive23);
        WorldMap.switchMap(JagString.parse("main"));
        rt4.Map map = WorldMap.currentMap;
        out.println("worldmap maps=" + countNodes(MapList.maps) + " main=" + map.name + " zoom=" + map.defaultZoom + " display=" + map.displayMinX + "," + map.displayMaxX + "," + map.displayMinZ + "," + map.displayMaxZ + " origin=" + map.originX + "," + map.originY);
        Component view = worldMapComponent(1400);
        int[] v = screenPosition(view);
        int cx = v[0] + view.width / 2, cy = v[1] + view.height / 2;
        // the loading bar, a step a frame, up to the labels
        for (int f = 0; f < 10 && WorldMap.loadPercentage < 70; f++) worldMapFrame("load" + f, 0, 0, 0, 0, hd, images, pixels);
        // the fonts (70 to 100) are drawn by AWT in Java and by a TrueType face in C++, so they cannot
        // match: the oracles skip them, and with no font WorldMap.renderMapLabels draws no labels
        WorldMap.loadPercentage = 100;
        out.println("worldmap loaded origin=" + WorldMap.originX + "," + WorldMap.originY + " size=" + WorldMap.width + "x" + WorldMap.length
                + " labels=" + WorldMap.labels.count + " elements=" + countNodes(WorldMap.mapElements) + " colors=" + FloTypeList.capacity);
        worldMapFrame("map", 0, 0, 0, 0, hd, images, pixels);
        // a drag: clicked at the centre, moved 60 left and 40 up, moved on, let go
        worldMapFrame("press", cx, cy, 1, 1, hd, images, pixels);
        worldMapFrame("drag", cx - 60, cy - 40, 1, 0, hd, images, pixels);
        worldMapFrame("drag2", cx - 100, cy + 30, 1, 0, hd, images, pixels);
        worldMapFrame("release", cx - 100, cy + 30, 0, 0, hd, images, pixels);
        // the zoom buttons' script ops: zoom to 100% over a few frames
        WorldMap.setTargetZoom(100);
        for (int f = 0; f < 4; f++) worldMapFrame("zoom" + f, 0, 0, 0, 0, hd, images, pixels);
        // pan to Lumbridge castle, and pulse the map icons of one function
        WorldMap.panToCoords(3222, 3218);
        WorldMap.highlightMapElement(1);
        for (int f = 0; f < 6; f++) worldMapFrame("pan" + f, 0, 0, 0, 0, hd, images, pixels);
        Mouse.pressedButton = 0;
        Mouse.lastMouseX = Mouse.lastMouseY = ScriptRunner.interfaceMouseX = ScriptRunner.interfaceMouseY = 0;
        WorldMap.clear(false);
    }

    public static void main(String[] args) throws Exception {
        File dir = new File(args[0]);
        cacheDir = dir;
        out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(args[1]), StandardCharsets.UTF_8)));
        boolean hd = false;
        File images = null;
        for (int i = 2; i < args.length; i++) {
            if (args[i].equals("--hd")) hd = true;
            else if (args[i].equals("--game")) game = true;
            else images = new File(args[i]);
        }
        initAllClasses(new File("build-oracle/classes"));  // run from the repository root

        dat = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.dat2"), "r", -1L), 5200, 0);
        BufferedFile idx255 = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx255"), "r", -1L), 6000, 0);
        master = new Cache(255, dat, idx255, 500000);
        Js5[] a = new Js5[29];
        if (game) {
            for (int i = 0; i <= 28; i++) a[i] = js5(dir, i);
            client.js5Archive0 = a[0]; client.js5Archive1 = a[1]; client.js5Archive2 = a[2]; client.js5Archive3 = a[3];
            client.js5Archive4 = a[4]; client.js5Archive5 = a[5]; client.js5Archive6 = a[6]; client.js5Archive7 = a[7];
            client.js5Archive8 = a[8]; client.js5Archive9 = a[9]; client.js5Archive10 = a[10]; client.js5Archive11 = a[11];
            client.js5Archive12 = a[12]; client.js5Archive13 = a[13]; client.js5Archive14 = a[14]; client.js5Archive15 = a[15];
            client.js5Archive16 = a[16]; client.js5Archive17 = a[17]; client.js5Archive18 = a[18]; client.js5Archive19 = a[19];
            client.js5Archive20 = a[20]; client.js5Archive21 = a[21]; client.js5Archive22 = a[22]; client.js5Archive23 = a[23];
            client.js5Archive24 = a[24]; client.js5Archive25 = a[25]; client.js5Archive26 = a[26]; client.js5Archive27 = a[27];
            W = 765;
            H = 503;
            GameShell.canvasWidth = W;
            GameShell.canvasHeight = H;
        } else {
            for (int i : new int[]{0, 1, 2, 5, 7, 8, 9, 13, 16, 17, 18, 19, 20, 21, 22, 26}) a[i] = js5(dir, i);
        }

        // client.mainLoad: config lists, collision maps
        if (!game) {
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
        IdkTypeList.init(a[7], a[2]);
        Equipment.init();
        }
        // client.init, game 0
        PlayerAppearance.destinationBodyColors = PlayerAppearance.GAME0_DESTINATION_BODY_COLORS;
        PlayerAppearance.sourceSkinColors = PlayerAppearance.GAME0_SOURCE_SKIN_COLORS;
        PlayerAppearance.destinationSkinColors = PlayerAppearance.GAME0_DESTINATION_SKIN_COLORS;
        PlayerAppearance.sourceBodyColors = PlayerAppearance.GAME0_SOURCE_BODY_COLORS;
        for (int i = 0; i < 4; i++) PathFinder.collisionMaps[i] = new CollisionMap(104, 104);
        int[] pixels = new int[W * H];
        SoftwareRaster.setSize(pixels, W, H);
        // Sprites.load tints the map sprites by a random amount
        if (game) seedMathRandom(529L);
        if (hd) initGl(a[8], a[13]);
        if (game) {
            // the frame buffer the minimap's drawing hands the raster back to
            int[] frame = pixels;  // (inside the class, pixels names FrameBuffer's own field)
            SoftwareRaster.frameBuffer = new FrameBuffer() {
                { this.pixels = frame; this.width = W; this.height = H; }
                @Override public void draw(java.awt.Graphics g) { }
                @Override public void drawAt(int x, int y, int w, java.awt.Graphics g, int h) { }
                @Override public void init(int w, int h, java.awt.Component c) { }
            };
            if (!hd) {
                Sprites.init(a[8]);
                Fonts.load(a[13], a[8]);
                Sprites.load(a[8]);
            }
            // client.mainLoad, every list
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
        }

        boolean textures = Preferences.highDetailTextures, groundTextures = Preferences.manyGroundTextures;
        boolean decor = Preferences.showGroundDecorations;
        int shadows = Preferences.sceneryShadowsType;
        boolean lighting = Preferences.highDetailLighting, water = Preferences.highWaterDetail;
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
            Preferences.highDetailLighting = !low && lighting;
            Preferences.highWaterDetail = !low && water;
            out.println("pass " + name + " zone=" + zoneX + "," + zoneY + " low=" + low + (hd ? " hd" : ""));

            // client.mainLoad: textures and brightness (setBrightness adds a random jitter)
            clearCaches();
            Js5GlTextureProvider textureProvider = new Js5GlTextureProvider(a[9], a[26], a[8], 20, !Preferences.highDetailTextures);
            Rasteriser.unpackTextures(textureProvider);
            if (hd) textureProvider.setCapacity(200);
            seedMathRandom(530L);
            Rasteriser.setBrightness(hd && Preferences.highDetailLighting ? 0.7F : 0.8F);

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
            LoginManager.underWaterMapFilesBuffer = new byte[4][];
            LoginManager.underWaterLocationsMapFilesBuffer = new byte[4][];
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
                    if (hd) {
                        int um = a[5].getGroupId(JagString.parse("um" + rx + "_" + ry));
                        int ul = a[5].getGroupId(JagString.parse("ul" + rx + "_" + ry));
                        LoginManager.underWaterMapFilesBuffer[r] = um == -1 ? null : a[5].fetchFile(um, 0);
                        LoginManager.underWaterLocationsMapFilesBuffer[r] = ul == -1 ? null : a[5].fetchFile(ul, 0);
                        byte[] umd = LoginManager.underWaterMapFilesBuffer[r], uld = LoginManager.underWaterLocationsMapFilesBuffer[r];
                        out.println("underwater " + rx + "_" + ry + " m=" + (umd == null ? -1 : umd.length) + " l=" + (uld == null ? -1 : uld.length));
                    }
                    r++;
                }
            }

            SceneGraph.hueJitter = 0;
            SceneGraph.lightnessJitter = 0;
            boolean underwater = false;
            if (hd && Preferences.highWaterDetail) {
                for (int i = 0; i < 4; i++) {
                    if (LoginManager.underWaterLocationsMapFilesBuffer[i] != null || LoginManager.underWaterMapFilesBuffer[i] != null) underwater = true;
                }
            }
            seedMathRandom(530L);
            SceneGraph.init(hd ? GlobalConfig.TILE_DISTANCE : 25, underwater);
            for (int i = 0; i < 4; i++) PathFinder.collisionMaps[i].clear();
            for (int i = 0; i < 4; i++) for (int x = 0; x < 104; x++) for (int y = 0; y < 104; y++) SceneGraph.renderFlags[i][x][y] = 0;
            if (hd) {
                ShadowManager.shadowMapImage.clear();
                for (int i = 0; i < 13; i++) for (int j = 0; j < 13; j++) ShadowManager.shadows[i][j].outputToSprite = true;
                LightingManager.clearLightGrid();
                FogManager.setDefaultChunksAtmosphere();
            }
            SceneGraph.load(false);
            LoginManager.readStaticTerrain(false);
            // the light follows the local player, which stands on PLAYERS[0]
            if (hd) FogManager.setLightPosition(PLAYERS[0][2] >> 3, PLAYERS[0][1] >> 3);
            LoginManager.readStaticLocs(false);
            out.println("loaded heights=" + hash3(SceneGraph.surfaceTileHeights) + " flags=" + hash3(SceneGraph.renderFlags)
                    + " overlays=" + hash3(SceneGraph.tileOverlays) + " underlays=" + hash3(SceneGraph.tileUnderlays));
            SceneGraph.buildScene(PathFinder.collisionMaps, false);
            if (hd) LightingManager.buildLightGrid();
            SceneGraph.setBaseLevel(SceneGraph.allLevelsAreVisible() ? 0 : SceneGraph.firstVisibleLevel);
            SceneGraph.unload();
            if (underwater) {
                SceneGraph.setUnderwater(true);
                SceneGraph.load(true);
                LoginManager.readStaticTerrain(true);
                LoginManager.readStaticLocs(true);
                SceneGraph.buildScene(PathFinder.collisionMaps, true);
                SceneGraph.unload();
                SceneGraph.setUnderwater(false);
            }
            if (hd) {
                for (int x = 0; x < 13; x++) for (int y = 0; y < 13; y++) ShadowManager.shadows[x][y].buildShadowMesh(SceneGraph.tileHeights[0], x * 8, y * 8);
            }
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

            for (int i = 0; i < PlayerList.size; i++) PlayerList.players[PlayerList.ids[i]] = null;
            PlayerList.size = 0;
            for (int n = 0; n < PLAYERS.length; n++) {
                int[] spec = PLAYERS[n];
                Player player = new Player();
                PlayerList.players[spec[0]] = player;
                if (spec[0] == 2047) PlayerList.self = player;
                else PlayerList.ids[PlayerList.size++] = spec[0];
                player.lastSeenLoop = client.loop;
                player.teleport(player.getSize(), spec[1], spec[2], true);
                player.decodeAppearance(appearance(spec, PLAYER_ITEMS[n]));
                player.targetAngle = player.currentAngle = PathingEntity.ANGLES[spec[3]];
                int idle = player.getBasType().idleAnimationId;
                int frames = 0;
                if (idle != -1) {
                    SeqType seq = SeqTypeList.get(idle);
                    frames = seq.frames == null ? 0 : seq.frames.length;
                    if (frames > 0) {
                        player.movementSeqId = idle;
                        player.movementSeqFrame = spec[8] % frames;
                        player.movementSeqNextFrame = (spec[8] + 1) % frames;
                        player.movementSeqDelayClock = 1;
                    }
                }
                int actionFrames = 0;
                if (spec[7] != -1) {
                    SeqType seq = SeqTypeList.get(spec[7]);
                    actionFrames = seq.frames == null ? 0 : seq.frames.length;
                    if (actionFrames > 0) {
                        player.seqId = spec[7];
                        player.seqFrame = spec[8] % actionFrames;
                        player.seqNextFrame = (spec[8] + 1) % actionFrames;
                        player.seqDelay = 0;
                        player.seqDelayClock = 1;
                    }
                }
                out.println("player " + spec[0] + " " + player.username + " size=" + player.getSize() + " bas=" + player.basTypeId
                        + " idle=" + idle + " frames=" + frames + " action=" + spec[7] + " frames=" + actionFrames
                        + " hash=" + player.appearance.getAppearanceHash() + " at=" + player.xFine + "," + player.yFine);
            }

            // Protocol: projectiles and spot anims; time starts at loop 0
            client.loop = 0;
            SceneGraph.projectiles.clear();
            SceneGraph.spotanims.clear();
            for (int[] spec : PROJECTILES) {
                int srcX = spec[1] * 128 + 64, srcY = spec[2] * 128 + 64, dstX = spec[3] * 128 + 64, dstY = spec[4] * 128 + 64;
                ProjAnim proj = new ProjAnim(spec[0], Player.plane, srcX, srcY, SceneGraph.getTileHeight(Player.plane, srcX, srcY) - spec[6],
                        client.loop + spec[8], spec[9] + client.loop, spec[10], spec[11], spec[5], spec[7]);
                proj.setTarget(dstY, client.loop + spec[8], -spec[7] + SceneGraph.getTileHeight(Player.plane, dstX, dstY), dstX);
                SceneGraph.projectiles.addTail(new ProjAnimNode(proj));
                out.println("projectile " + spec[0] + " seq=" + SpotAnimTypeList.get(spec[0]).seqId
                        + " frames=" + seqFrames(SpotAnimTypeList.get(spec[0]).seqId));
            }
            for (int[] spec : TILE_SPOTANIMS) {
                int x = spec[1] * 128 + 64, y = spec[2] * 128 + 64;
                SpotAnim spotAnim = new SpotAnim(spec[0], Player.plane, x, y, SceneGraph.getTileHeight(Player.plane, x, y) - spec[3], spec[4], client.loop);
                SceneGraph.spotanims.addTail(new SpotAnimNode(spotAnim));
                out.println("spotanim " + spec[0] + " seq=" + SpotAnimTypeList.get(spec[0]).seqId
                        + " frames=" + seqFrames(SpotAnimTypeList.get(spec[0]).seqId));
            }
            for (int[] spec : ENTITY_SPOTANIMS) {
                PathingEntity e = spec[0] >= 0 ? NpcList.npcs[spec[0]] : PlayerList.players[-spec[0] - 1];
                int frames = seqFrames(SpotAnimTypeList.get(spec[1]).seqId);
                e.spotAnimId = spec[1];
                e.spotAnimStart = client.loop;
                e.spotAnimFrame = frames == 0 ? 0 : spec[2] % frames;
                e.spotAnimNextFrame = frames == 0 ? -1 : (spec[2] + 1) % frames;
                e.spotAnimDelayClock = 1;
                e.spotAnimY = spec[3];
                out.println("entity spotanim " + spec[1] + " frames=" + frames);
            }

            if (game) {
                runGame(name, hd, images, pixels);
                continue;
            }
            for (int v = 0; v < VIEWS.length; v++) {
                int[] view = VIEWS[v];
                int camX = view[0] * 128 + 64, camY = view[1] * 128 + 64;
                int camZ = SceneGraph.getTileHeight(0, camX, camY) - view[2];
                // ScriptRunner.renderGameScene: entities are added to the scene for one frame
                ScriptRunner.clearTileEntityCounts();
                ScriptRunner.addPlayersToScene(true);
                ScriptRunner.addNpcsToScene(true);
                ScriptRunner.addPlayersToScene(false);
                ScriptRunner.addNpcsToScene(false);
                client.loop += 3;
                Protocol.sceneDelta = 3;
                ScriptRunner.updateSceneProjectiles();
                ScriptRunner.updateSceneSpotAnims();
                if (hd) {
                    ScriptRunner.calculateViewportBounds(W, 0, H, 0, true);
                    int left = ScriptRunner.viewportLeft, top = ScriptRunner.viewportTop;
                    int width = ScriptRunner.viewportWidth, height = ScriptRunner.viewportHeight;
                    GlRaster.setClip(left, top, left + width, top + height);
                    GlRenderer.setupPerspectiveView(left, top, width, height, width / 2 + left, top + height / 2, (float) view[3] * 0.17578125F,
                            (float) view[4] * 0.17578125F, ScriptRunner.viewportZoom, ScriptRunner.viewportZoom);
                    GlRenderer.restoreLighting();
                    GlRenderer.setDepthTestEnabled(true);
                    GlRenderer.setFogEnabled(true);
                    int fog = FogManager.updateAtmosphere(Protocol.sceneDelta, PlayerList.self.movementQueueY[0] >> 3, Preferences.brightness,
                            PlayerList.self.movementQueueX[0] >> 3);
                    LightingManager.updateAllLightAnimations(client.loop, !Preferences.flickeringEffectsOn);
                    GlRenderer.clearColorAndDepthBuffers(fog);
                    MaterialManager.setCameraTransform(view[3], camY, camZ, camX, view[4]);
                    GlRenderer.animationClock = client.loop;
                    SceneGraph.setPlainTile(camX, camZ, camY, view[3], view[4], null, ScriptRunner.roofGroupMaxHeight, ScriptRunner.roofGroupMinX,
                            ScriptRunner.roofGroupMaxX, ScriptRunner.roofGroupMaxZ, ScriptRunner.roofGroupMinZ, 1, (byte) 1, camX >> 7, camY >> 7);
                    LightingManager.resetActiveLights();
                    MaterialManager.setCameraTransform(0, 0, 0, 0, 0);
                    ScriptRunner.clearSceneScenery();
                    readPixels(pixels);
                } else {
                    SoftwareRaster.setClip(0, 0, W, H);
                    Rasteriser.prepare();
                    SoftwareRaster.fillRect(0, 0, W, H, 0);
                    SceneGraph.setPlainTile(camX, camZ, camY, view[3], view[4], null, ScriptRunner.roofGroupMaxHeight, ScriptRunner.roofGroupMinX,
                            ScriptRunner.roofGroupMaxX, ScriptRunner.roofGroupMaxZ, ScriptRunner.roofGroupMinZ, 1, (byte) 1, camX >> 7, camY >> 7);
                    ScriptRunner.clearSceneScenery();
                }
                textureProvider.resetAnimatedTextures(Protocol.sceneDelta);
                long h = FNV0;
                for (int p : pixels) h = fnv(h, p);
                out.println("view " + v + " cam=" + camX + "," + camY + "," + camZ + " pitch=" + view[3] + " yaw=" + view[4] + " pixels=" + h);
                if (images != null) writePpm(new File(images, (hd ? "hd-" : "") + name + "-view" + v + ".ppm"), pixels);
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
