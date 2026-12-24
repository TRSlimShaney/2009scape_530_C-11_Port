# RT4 (2009scape) Client: Java → C++11 Porting Plan

Source: `java_src/rt4-client-master` (fork of Pazaz/RT4-Client, revision 530 client).
Target: a native C++11 client that matches the Java client's behaviour exactly: same protocol, same cache format, same output in SD and HD.

---

## 1. What we are porting (survey)

| Module | Files | Lines | Notes |
|---|---|---|---|
| `client/src/main/java/rt4` | 355 | ~94,450 | The game. One flat package. |
| `client/src/main/java/plugin` (+ `api`, `annotations`) | 15 | ~1,400 | Plugin loader (URLClassLoader) + plugin API |
| `client/src/main/kotlin` | 1 | small | `RoofVisibilityHandler.kt` (plugin API) |
| `signlink` | 7 | ~900 | Platform glue: files, cursor, fullscreen, audio source, clock |
| `deob-annotations` | 4 | 40 | `@OriginalMember`/`@Pc` annotations (no runtime role) |
| `playground`, `plugin-playground` | 4 | ~850 | Not shipped; skip (`plugin-playground` is not in this repository) |

The largest files are `ScriptRunner` (5,976 lines), `SceneGraph` (5,530), `Rasteriser` (3,777), `Protocol` (3,610), `GlModel` (3,576), `SoftwareModel`, `RawModel`, `WorldMap`, `MiniMenu`, `client`, `LoginManager`, and `SoundPcmStream`.

### Platform dependencies found

| Java dependency | Where (files) | C++ replacement |
|---|---|---|
| **JOGL `GL2`** fixed-function GL (display lists, `glTexEnvi`, fog, lights, ARB vertex programs, VBOs). About 95 distinct GL entry points | 26 files: `GlRenderer`, `GlModel`, `GlTile`, `*MaterialRenderer`, `ShadowManager`, `LightingManager`, `FogManager`, … | OpenGL **compatibility profile** via **glad** (GL 2.1 + ARB extensions). The calls map almost 1:1 (`gl.glFoo(...)` → `glFoo(...)`) |
| **AWT** Frame/Canvas, events, `Image`/`BufferedImage`, `ImageProducer` | 25 files: `GameShell`, `GameCanvas`, `FrameBuffer*`, `Keyboard`, `Mouse`, `JavaMouseWheel`, `DisplayMode`, `LoadingBarAwt`, `Fonts` | **SDL2**: window, GL context, input, and a streaming texture for the SD framebuffer |
| **javax.sound.sampled** | `JavaAudioChannel`, `SignLink` | SDL2 audio callback (or a queue) |
| `java.net` sockets, URL fetches | `BufferedSocket`, `client`, `LoginManager`, `WorldList`, `CreateManager`, `JagString` | Thin BSD/Winsock wrapper (C++11, no Boost) |
| `java.math.BigInteger` (RSA login block) | `Buffer`, `GlobalConfig` | Small bigint `modPow` (e.g., vendored mini-gmp, or ~200 lines of our own code) |
| `java.util.zip` (GZIP) | cache/JS5 | zlib (`inflate` with raw deflate + gzip header parsing) |
| Bzip2 | `Bzip2Decompressor` (already in Java) | Port directly |
| Gson config | `GlobalJsonConfig`, `PluginRepository` | **nlohmann/json 3.x** (works with C++11) |
| `javax.imageio` PNG | `SpritePNGLoader` (plugin API) | **stb_image** |
| AWT `Font` (3 uses: loading bar and fallback text) | `Fonts`, `LoadingBarAwt` | **stb_truetype** with a bundled TTF, or draw the loading bar with the game's own `Font` |
| `java.lang.reflect` (**ReflectionCheck**: the server's anti-cheat reflection queries) | `ReflectionCheck`, `SignLink` | Cannot be reproduced; answer with the same error codes Java sends for a missing class or member (see Risks) |
| URLClassLoader plugins + Kotlin | `plugin/*` | Deferred (Phase 9) |
| Threads (`Thread`, `synchronized`, `wait/notify`) | ~30 files (`AudioThread`, `BufferedSocket`, `GameShell`, `Js5*`, `MouseRecorder`, …) | `std::thread`, `std::recursive_mutex` (Java monitors are reentrant), `std::condition_variable_any` |
| `SoftReference` | `SoftReferenceNode*` | Hard reference plus the existing LRU size cap |
| `java.util.Random` (8 uses), `Math.random` (61 uses) | various | **Exact port of Java's 48-bit LCG**. Required wherever results must match the Java client |

### Java-language hazards (measured)

- **~1,940 static fields and ~1,860 static methods.** The decompiled code is mostly global state. Java initializes a class lazily on first use. C++ initializes globals in an unspecified order across files (the "static init order fiasco").
- **231 uses of `>>>`** (unsigned shift). Java `int` arithmetic wraps on overflow, while signed overflow is undefined behaviour in C++. The code relies on wrapping everywhere: hashing, ISAAC, texture noise, and fixed-point math.
- **164 `catch` blocks.** Some of them silently catch `NullPointerException` or `ArrayIndexOutOfBoundsException`. C++ raises neither, so the code would crash or corrupt memory instead.
- Java `byte` is signed and `char` is 16-bit unsigned. `long` is 64-bit on every platform, while C++ `long` is 32-bit on Windows.
- **No GC.** Objects are shared freely: nodes sit in several linked lists and hash tables at once, and models and sprites are cached.
- Classes reference each other in cycles (they all live in one package), so C++ needs forward declarations and strict header discipline.
- Java string use is light (~1,100 occurrences). The game text is already byte-based (`JagString`).

---

## 2. Guiding principles

1. **Translate first, refactor later.** Keep a 1:1 mapping: one Java class becomes one `.h`/`.cpp` pair with the same names, the same method order, and the same field names. Carry each `@OriginalMember(owner="client!wi", name="X")` annotation over as a trailing comment. Every C++ line can then be traced back to Java and to the original obfuscated client. Clean up only after we can show the port behaves the same.
2. **Behaviour parity is the spec.** The Java client stays the oracle. Every subsystem gets a differential test against it (see §6).
3. **Stay inside C++11.** No `std::make_unique` (ship a 5-line polyfill), no `std::optional`/`string_view`/`filesystem`. Use `<cstdint>` fixed-width types everywhere.
4. **Small, isolated platform layer.** Game code never calls SDL, OS, or socket APIs directly. It goes through `platform/` interfaces, which take over the role of `signlink`.
5. **Port SD before HD.** The software renderer is pure integer math on `int[]` pixel buffers, so it is the safest way to get to a playable client. HD comes after that.

---

## 3. Target architecture

```
rt4-c++11/
  CMakeLists.txt                 # C++11, warnings-as-errors in CI, -fwrapv / MSVC equivalent
  third_party/                   # SDL2, glad, zlib, nlohmann/json, stb_image, stb_truetype, (mini-gmp)
  src/
    jvm/                         # "Java runtime shim": the only place Java semantics live
      jtypes.h                   # jbyte=int8_t, jchar=uint16_t, jint=int32_t, jlong=int64_t
      jmath.h                    # wrapping add/mul/neg, ushr(>>>), idiv with /0 check, f2i/d2i saturating casts
      JArray.h                   # JArray<T>/JArray2D: length, optional bounds checks (debug), null-able
      Ref.h                      # intrusive ref-counted pointer (see §4.3)
      JString.h                  # UTF-8 std::string helpers + String.hashCode, Integer.toString, etc.
      JRandom.h                  # exact java.util.Random
      JThread.h / Monitor.h      # Thread wrapper, synchronized (recursive_mutex), wait/notify
      Exceptions.h               # RuntimeException hierarchy actually thrown/caught by game code
      BigInteger.h               # modPow only
    platform/                    # replaces signlink + AWT/JOGL/javax.sound
      Window, Input (SDL → Java VK keycodes), Audio, Socket, FileOnDisk, Clock, Browser, Cursor, FullScreen
    rt4/                         # 1:1 port of the rt4 package (355 classes)
    plugin/                      # Phase 9
  tests/
    golden/                      # outputs dumped by the Java client harness
    unit/                        # per-subsystem tests (Catch2 v2: C++11-compatible)
  tools/
    java2cpp/                    # skeleton generator (see §5)
    java-oracle/                 # tiny Java harness that dumps golden data (lives in playground/)
```

**Build:** CMake ≥ 3.10. Supported toolchains are MSVC 2015+ (`/std:c++14` is MSVC's lowest switch, so enforce C++11 by convention and CI gcc), GCC 4.9+ with `-std=c++11 -fwrapv`, and Clang. Targets are Windows x64 first, then Linux, then macOS. A native build may fix HD on macOS, which the README says JOGL currently cannot do.

---

## 4. Key translation decisions

### 4.1 Primitive semantics
- Java `int` maps to `int32_t`. All arithmetic that can overflow either goes through `jmath.h` helpers or relies on `-fwrapv` (GCC/Clang). MSVC wraps in practice, and CI will catch any regressions. Prefer `-fwrapv` together with UBSan in debug builds.
- `a >>> b` becomes `ushr(a, b)`, which is `(int32_t)((uint32_t)a >> (b & 31))`. Java masks every shift count (`& 31` for int, `& 63` for long), and C++ does not, so all shifts go through helpers or get audited.
- Java `long` maps to `int64_t`, never `long`.
- `(int) someFloat` follows Java's saturating cast: NaN becomes 0 and out-of-range values clamp. Use `jmath::d2i`.
- Integer division and modulo: Java truncates and C++11 also truncates, so they match. Division by zero throws in Java and is UB in C++, so audit those sites.
- `char`/`String.charAt` use `uint16_t`, wherever the text is not already a `JagString` byte array.

### 4.2 Arrays
- `int[]` becomes `JArray<int32_t>`, a ref-counted heap block with `.length`. It may be null and is shared by reference, as in Java. Hot pixel buffers (`SoftwareRaster.pixels`, z-buffers) expose a raw `int32_t*` for the inner loops.
- Multidimensional arrays (`int[][][]`, which are common in `SceneGraph`) become `JArray<JArray<int>>` at first. Flatten them later, after profiling.
- Debug builds bounds-check `operator[]` and throw `ArrayIndexOutOfBounds`. Release builds have no checks.

### 4.3 Object lifetime (replacing GC)
- Every class that Java allocates with `new` and shares goes through `Ref<T>`. `Ref<T>` is an intrusive, non-atomic refcount on a common `JObject` base. Ref counts that cross threads (audio streams, JS5 requests) use atomic counts.
- **Linked lists (`Node`, `SecondaryNode`):** `next` owns its target and `prev` is a raw pointer, which breaks the cycles. `unlink()` already exists in the Java code and keeps the same semantics.
- Hash tables and caches own their entries through `Ref`. `SoftReferenceNode` becomes a hard reference, and memory stays bounded by the LRU caps already in `LruHashTable` and `SoftLruHashTable`.
- Add a leak-check pass in Phase 10. Reference cycles outside the lists (entity ↔ scene, component ↔ parent) get fixed case by case with raw back-pointers.
- *Rejected alternatives:* `std::shared_ptr` doubles the size of every pointer and turns cycles into silent leaks. A Boehm GC is tempting, but it complicates threads and debugging and still needs every allocation changed.

### 4.4 Statics and initialization order
- Each Java class with statics gets the same treatment. Its static fields become `static` data members defined in that class's `.cpp`, with **trivial initializers only**.
- Any non-trivial `static {}` block or initializer is moved into `ClassName::clinit()`. A generated `StaticInit.cpp` calls every `clinit()` from `main()` in an order taken from the Java dependency graph. Running the Java client with `-verbose:class` gives the real order, which we record once.

### 4.5 Exceptions
- Port `try/catch(Exception|Throwable)` directly, but audit all 164 sites. Classify each one as (a) catching I/O or protocol errors, which we keep; (b) catching NPE/AIOOBE as control flow, which we replace with explicit checks; or (c) a deob "catch and report" wrapper (`TracingException`), which becomes logging plus a rethrow.

### 4.6 Threads
- `synchronized(x)` becomes `std::lock_guard<std::recursive_mutex>` on a per-object monitor. Only the classes that actually synchronize get a mutex member.
- `wait()/notify()` use `std::condition_variable_any`.
- The threads involved are the game loop, the JS5 network reader, the socket writer, the audio thread, and the `MouseRecorder`.

### 4.7 Rendering
- **SD:** port `SoftwareRaster`, `Rasteriser`, `SoftwareModel`, and the sprites unchanged. Each frame, upload the `int32_t` ARGB buffer to an SDL streaming texture. This replaces `FrameBuffer`, `BufferedImageFrameBuffer`, and `ImageProducerFrameBuffer`.
- **HD:** create a GL 2.1 compatibility context with SDL and load the entry points with glad (core 2.1 plus `ARB_vertex_program`, `ARB_vertex_buffer_object`, and multitexture). The Java code passes the `GL2` object around. Calls change from `gl.glX(...)` to `glX(...)`, `GL2.GL_FOO` becomes `GL_FOO`, and NIO `FloatBuffer`/`ByteBuffer` become raw arrays. Display lists and the ARB programs stay as they are. Moving to a modern renderer is out of scope.
- `GlCleaner` (deferred GL deletion from finalizers or other threads) becomes a queue drained on the GL thread.

### 4.8 Input
- Translate SDL keycodes into **Java `KeyEvent.VK_*` codes** at the platform boundary. `Keyboard` can then keep its existing tables (the original applet's key maps) unchanged. The same applies to mouse buttons and wheel deltas.

### 4.9 ReflectionCheck (anti-cheat)
- The server can ask the client to reflect on its own classes. Native code cannot answer truthfully. Answer every request with the error status that Java sends for `ClassNotFoundException`/`SecurityException`. 2009scape does not depend on these replies. Verify that against the server source or a packet capture before shipping.

---

## 5. Translation workflow (how we actually move 96k lines)

1. **Skeleton generator (`tools/java2cpp`).** Write a small tool on JavaParser, which runs on the JVM and is easiest to use from the existing Gradle build. For each class it emits:
   - a header with the class declaration, base class, fields (types mapped per §4), static members, method signatures, forward declarations for referenced classes, and the `@OriginalMember` comments;
   - a `.cpp` with static definitions and method stubs containing the **original Java body as a comment**.

   This takes care of the mechanical 30–40% of the work and removes most typing errors.
2. **Hand-port the method bodies** class by class, in dependency order (§7). A regex pass handles the safe rewrites: `>>>`, `.length`, `GL2.`, `gl.`, `new int[n]`, and `instanceof` → `dynamic_cast`.
3. **Porting ledger.** `PORTING_STATUS.md` lists all 370 files with columns *skeleton / bodies / compiles / tested / reviewed*.
4. **Compile continuously.** Stubs throw `NotPorted("Class::method")`, so the binary links from day one and runtime coverage shows what is left.

---

## 6. Verification strategy (differential testing against Java)

The Java client is the reference implementation. Add a Java "oracle" harness in `playground/` that reuses the real classes and dumps:

| Subsystem | Golden data | C++ test |
|---|---|---|
| Buffer / ISAAC / bzip2 / gzip / XTEA / RSA | byte streams, keystreams | byte-exact |
| JS5 cache (`Cache`, `Js5Index`, archives) | every group's CRC and decompressed hash | exact |
| Config types (`LocType`, `NpcType`, `ObjType`, `SeqType`, …) | JSON dump of decoded fields for every ID | exact |
| Procedural textures (`TextureOp*`: 39 ops) | rendered texture PNGs | pixel-exact |
| Sprites, fonts, `Rasteriser`, `SoftwareModel` | offscreen SD renders of fixed scenes and models | pixel-exact |
| Sound synth, MIDI, Vorbis | PCM dumps | sample-exact (or within ±1) |
| CS2 `ScriptRunner` | per-opcode test scripts, final VM state | exact |
| Protocol | packet traces (login + 5-minute scripted session) recorded from both clients | identical outbound bytes |
| HD | screenshots compared with a tolerance (drivers differ) | visual and perceptual diff |

Deterministic randomness: inject a fixed seed into both `JRandom` and `Math.random` for these tests.

CI: Windows (MSVC) and Linux (GCC with `-fsanitize=address,undefined`) builds, plus the golden tests, on every commit.

---

## 7. Phased roadmap

Each phase ends in a demonstrable milestone.

### Phase 0: Foundations (1–2 weeks)
- CMake project, vendored third-party libraries, CI.
- The `jvm/` shim (§3), with unit tests for wrapping math, `ushr`, d2i, `JRandom` versus Java output, and `String.hashCode`.
- `java2cpp` skeleton generator. Generate all 370 skeletons and make them link with stubs.
- Java oracle harness in `playground/`.
- **Milestone:** an empty linking binary and a green CI with shim tests.

### Phase 1: Data layer (2–3 weeks)
`Buffer`, `JagString`, `IsaacRandom`, `Bzip2Decompressor`, gzip, the `Node`/`SecondaryNode`/`HashTable`/`LruHashTable`/`IntHashTable` family, `FileOnDisk`, `BufferedFile`, `Cache`, `Js5Index`, `Js5` archive providers (disk only), `GlobalConfig`/`GlobalJsonConfig`.
- **Milestone:** read a real 530 cache from disk and match every group against the oracle.

### Phase 2: Asset decoding (3–4 weeks)
All `*Type` config classes and their lists, `RawModel`, `SoftwareModel` (decode side), `AnimFrameset`/`AnimBase`, `TextureOp*` and the texture providers, `SoftwareSprite`/`IndexedSprite`/`SoftwareAlphaSprite`, `Font`/`WorldMapFont`, `LocalizedText`.
- **Milestone:** config, texture, and sprite goldens all pass.

### Phase 3: Platform layer + SD shell (2–3 weeks)
`platform/` (SDL window, input → VK codes, clock, cursor, fullscreen, browser), `GameShell` main loop (keeping the README's decoupled update/render loop), `GameCanvas`, the SD frame buffer, `SoftwareRaster`, `Rasteriser`, the loading bar, and `Keyboard`/`Mouse`/`MouseWheel`.
- **Milestone:** the window opens and the title/login screen renders in SD from the cache.

### Phase 4: Networking & login (2–3 weeks)
`BufferedSocket` (with its writer thread), `Js5NetQueue`/`Js5CacheQueue` (online cache updates), `WorldList`, `LoginManager` (RSA via bigint, ISAAC), and the packet framing in `Protocol`.
- **Milestone:** connect to the 2009scape test server, download or verify the cache, log in, and match the oracle's packet trace.

### Phase 5: Game world in SD (6–8 weeks; the largest phase)
`SceneGraph`, `CollisionMap`, `PathFinder`, map loading, the entity classes (`PathingEntity`, `Player`, `Npc`, `PlayerAppearance`, projectiles, spot anims, ground items), `NpcList`/`PlayerList` updates, `MiniMap`, `MiniMenu`, the interface system (`Component`, `InterfaceList`), `ScriptRunner` (CS2), `Cs1ScriptRunner`, chat, and the remaining handlers in `Protocol`.
- Split the work by vertical slice: walk around, then talk to an NPC, open interfaces, use inventory/bank, and fight.
- **Milestone:** fully playable in SD mode.

### Phase 6: Audio (1–2 weeks)
`AudioChannel` on SDL audio, `AudioThread`, `PcmStream`/`MixerPcmStream`, `SoundPcmStream`, `MidiPcmStream`, `VorbisSound`, and the synth.
- **Milestone:** music and sound effects play, and the PCM goldens pass.

### Phase 7: HD renderer (4–6 weeks)
`GlRenderer` (SDL GL context, vsync / refresh-rate FPS), `GlModel`, `GlTile`, `GlSprite`/`GlAlphaSprite`/`GlIndexedSprite`/`GlFont`/`GlRaster`, `GlTexture`, `GlVertexBufferObject`, the material renderers (water, liquid, underwater, waterfall, specular), `LightingManager`, `FogManager`, `ShadowManager`, `ParticleSystem`, `GlCleaner`, and the HD view distance and bilinear options.
- **Milestone:** HD parity screenshots on Windows and Linux. Try macOS.

### Phase 8: World map, deviations, polish (2 weeks)
`WorldMap`, the remaining options from the README "Deviations" section (tweening, shift-click, login music volume, the Diango's Workshop light fix, varp size 3500, middle-mouse camera), config flags, and the screenshot and browser helpers.
- **Milestone:** feature parity with the Java fork, apart from plugins.

### Phase 9: Plugins (optional, 2–4 weeks)
The current system loads Java/Kotlin plugins with `URLClassLoader`, so the existing plugins cannot run natively. Options:
1. A **C ABI DLL/.so plugin interface** that mirrors `plugin.api.API`. Fastest to build, but plugin authors must write C++.
2. **Embed Lua (sol2 needs C++14; plain Lua C API is fine)** and port the popular plugins. Recommended for a community client.
3. Drop plugins.

### Phase 10: Hardening (ongoing, 2 weeks focused)
ASan/UBSan soak tests, leak audit of `Ref` cycles, profiling and flattening of hot multidimensional arrays, removal of debug bounds checks from hot paths, and crash reporting.

**Rough total:** 6–9 months for one experienced developer. Phases 2/3 and 6/7 can run in parallel with 2–3 people, which brings it to about 3–4 months.

---

## 8. Risks & mitigations

| Risk | Impact | Mitigation |
|---|---|---|
| Overflow or shift semantics differ in subtle ways (hashes, ISAAC, noise textures) | Corrupt data, failed login, wrong visuals | `-fwrapv`, `jmath` helpers, UBSan, byte-exact goldens |
| Static init order | Crashes at startup or nondeterministic state | Trivial static initializers only, plus the explicit `clinit()` sequence (§4.4) |
| Code that relied on GC or exceptions (NPE/AIOOBE swallowed) | Crashes and memory corruption | Audit all 164 catches, debug bounds checks, ASan |
| Lifetime bugs with `Ref` cycles | Leaks | Raw back-pointers on `prev`/parent links, leak counters per class in debug |
| Threading races hidden by the JVM memory model | Heisenbugs in JS5 and audio | Recursive monitors kept exactly where Java had them, plus TSan runs on Linux |
| Legacy GL on modern drivers or macOS | HD fails on some platforms | GL 2.1 compat is widely supported. Treat a GL 3.3 core renderer as a separate project later |
| `ReflectionCheck` answers | Server flags the client | Confirm 2009scape's server behaviour first. Mimic the Java "not found" replies |
| Float math differences (`Math.sin/pow/atan`: about 160 uses) | Tiny visual differences | Mostly used for precomputed tables. Compare tables with a tolerance, or bake Java-generated tables in where exactness matters |
| Scope creep (refactoring during the port) | The port never finishes | Rule 1: refactor only after parity |
| Upstream Java fork keeps changing | Drift | Pin a commit hash now. Later, port upstream diffs by `@OriginalMember` mapping |

---

## 9. Immediate next steps

1. Pin the source revision. `java_src` is not a git repo, so record the upstream commit or a tarball hash.
2. Run `git init` in `rt4-c++11/`, set up the CMake skeleton and vendored libraries, and add CI.
3. Build the `jvm/` shim and its unit tests against Java output.
4. Write `tools/java2cpp`, generate the skeletons, and get a stub binary linking.
5. Add the Java oracle harness and dump the first goldens (Buffer, ISAAC, cache index CRCs).
6. Start Phase 1.
