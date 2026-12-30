# How the client is built

For anyone changing the code. What the player sees is in [README.md](README.md), the gamepad in
[GAMEPAD_PLAN.md](GAMEPAD_PLAN.md), and how the code came to be native C++ in
[NATIVE_PLAN.md](NATIVE_PLAN.md).

The client began as a line-by-line translation of the Java client in `java_src`. The tag `java-matching`
marks the last commit that still matched it that way, with the notes from the translation
(`PORTING_PLAN.md`, `PORTING_STATUS.md`). The code has been rewritten since, but one rule stands: **the
client does what the Java client does**, unless a difference is listed below. The recorded results of the
Java client are the judge of that, and are never made anew to let a change pass.

## Parts

Each folder of `src` uses the ones above it in this list, with exceptions where the game's parts need each
other.

| Folder | What is in it |
|---|---|
| `core` | Text in the game's own character set, byte buffers, shared objects and arrays, containers, errors, options |
| `platform` | All that touches the system: window, input, sound output, sockets, OpenGL, pictures. Nothing else includes SDL |
| `cache` | The files of the game: the cache on disk, downloads, and archives (`Js5`) over both |
| `config` | What the archives say about items, characters, objects, animations and so on; settings |
| `audio` | Decoders, the synthesiser, MIDI and the mixer |
| `graphics` | Models, textures, sprites, fonts and the two renderers |
| `world` | The scene, map loading, everyone and everything in it, the camera, path finding |
| `net` | Login, new accounts, the world list, and a function for each packet of the server |
| `ui` | Interfaces, menus, chat, the maps, and the F10 menu |
| `script` | The interfaces' scripts: tables with a small function for each instruction |
| `gamepad` | Controller support |
| `client` | Start-up, loading, the main loop |

Standard detail (SD) is drawn by the processor (`SoftwareRaster`, `Rasteriser`, `SoftwareModel`), high detail
(HD) with OpenGL (`GlRenderer`, `GlModel`, `Materials`). Both stand behind the same `Model`, `Sprite` and
`Font`.

## Smooth movement

The game moves in 50 steps a second. `SmoothMotion` remembers where people and the camera were before each step,
and while the scene is drawn they are put on the way from there to where they are; then they are put back, so the
game, and what the server is told, never know. It shows them up to 20 ms late. In HD the camera has fractions as
well (`Camera::more`): everything placed on the picture has to use them, or it shakes. "Smooth movement" in the
port's menu turns it off. Tests don't run the game's loop, and without that it is off.

## Drawing speed

HD waits for the graphics driver's own thread, not for the graphics card. What was measured on an AMD card:

- Changing the vertex buffers between models costs the most that can be avoided, so models that stay the same
  share a few large buffers (`GlModelArrays`). Vertex array objects were tried for this and were slower.
- Changing textures costs as much, but draws can't be put in order of texture: where surfaces meet, the order
  shows. Doing it only where it can't show saves too little.
- Matrix calls and the number of vertices hardly matter.
- `SceneRenderer` keeps how far each tile is in an array of bytes, as looking into all tiles each frame took a
  fifth of the time.

`-Drt4.frameTimes=<file>` writes when each frame was done; use `-DclientFps=2000` to go without a limit.

## Rules the code depends on

- **C++11**, without compiler extensions.
- **An `int` must not overflow.** What may wrap around, as hashes, noise, and drawing far off the picture do, is
  a `Wrapping` or a `uint32_t`; `-DRT4_FIND_OVERFLOWS=ON` finds what was missed. Shifts to the left may push
  bits out, which the compilers used here define. Shifts by more than the width, division by zero and
  conversion of large fractions go through `core/Arithmetic.h`. `-ffp-contract=off` keeps fractions the same
  on every processor.
- **Everything has one owner**, unless "Who owns what" says otherwise. The owner has it as a plain value, a
  standard container, an `Owned` (a `std::unique_ptr` that checks for null), a `UniqueArray`, `FixedArray` or
  `Grid`. Others get a `T&`, a `Borrowed` if it can be missing, or an `ArrayView`; they don't keep those longer
  than the call, except for what lives as long as the client.
- **`Ref` and `Array` count their references** (`core/Object.h`, `core/Array.h`), for what is really shared. Take
  them as const references.
- **`RT4_CHECKED`** (off by default, on in the builds for tests) makes a null reference or an index outside an
  array throw an `Error`. Bad data must not get that far: what reads it turns it down, with `at()`, `need()` or
  an `Error` of its own. A plain array (`int x[4]`) is only checked by `RT4_HARDENED`: a number from a file or
  the server has to be checked before it is an index for one.
- **There are no global values** outside `core` and `platform`. `Client` (`client/Client.h`) owns one object of
  each kind (`client.scene`, `client.chat`, ...), and `main` owns the client. A function that needs any of them
  takes a `Client& client` first; an object that needs them all the time keeps it as `client_`; scripts have
  `s.client`. Take what you need out of it before a loop over triangles or pixels.
- **`Hidden`** is what only one source file knows of a class: declared in the header, defined in the `.cpp`. There
  a method starts with `Hidden& my = *hidden;`.
- **Text is `Text`**, in the game's character set. It is converted only where it enters or leaves: files,
  the network, the clipboard.
- **Archives are asked by group, then file**, and answer with nothing while a download is under way. Code that
  loads has to be able to come back later.

## Who owns what

| Thing | Owner |
|---|---|
| All that follows here | `Client`, which makes it in the order of `Client::Parts` and removes it the other way round |
| Archives, the files and queues behind them | `Archives`, for as long as the client runs; everyone else borrows them |
| The connection to the server | `Protocol`; the one for downloads goes to `Js5NetQueue` |
| Tiles, the ground, walls, decorations | `SceneGraph`'s grids, and the `Tile` in them |
| Lamps and the light they throw | `Lights` |
| Textures, the picture to draw on | `Rasteriser`, `SoftwareRaster` |
| Which interfaces are open, what the server allows in them | `InterfaceList`, as values |
| Songs and sounds being decoded, and the setup that all Vorbis sounds share | `MidiPlayer`, `SoundPlayer` |

Shared (`Ref`, `Array`), and why:

- **What a cache holds**: types of `config`, models, sprites, fonts, scripts. A cache drops the oldest when it is
  full, while others may still use it.
- **Models**: copies share the arrays and buffers that they don't change, which most of them don't.
- **What is in the scene** (`Entity`): players, NPCs, items and effects are in the lists of `world` and on tiles.
  `Scenery` is on each tile it covers.
- **Components**, their lists of children and the arguments of their scripts: a script can remove a component, or
  close the interface, that is being drawn or whose scripts are waiting.
- **Animation frames** (`AnimFrame`, `AnimBase`): several frames have the same base, and a loop needs frames of
  several sets at once.
- **Sounds, streams and channels, requests for files, names of computers**: another thread has them too.
- **The bytes of files** (`Array<int8_t>`): the archive keeps them while others read them.
- **The pixels of a picture**: `SoftwareRaster` draws on a sprite's as well as on the window's.

## Threads

- The **main thread** owns the window and hands input on.
- The **game thread** runs everything else, 50 cycles a second and as many frames as the limit allows. It
  holds the OpenGL context.
- The **sound thread** mixes. The game leaves it work in queues under a lock.
- Others read and write files, look up addresses, connect, write to the server, record the mouse and
  sharpen textures. They answer through objects the game looks at each cycle.

The program leaves without running destructors (`core/QuickExit.h`), since OpenGL is gone by then.

## Tests

`ctest` runs them all. Configure the build for them with `-DRT4_CHECKED=ON`: without it a null reference or a
bad index goes unnoticed. What people play is built without it. Those marked * need a revision 530 cache in
`testdata/cache530` and the Java client's results in `testdata/golden`, written by the scripts in
`tools/java-oracle`. Neither is in the repository. Tests that need a client have one of their own
(`tests/support/TheClient.h`).

| Test | What it compares or checks |
|---|---|
| `arithmetic`, `phase1` | Numbers, text, buffers, containers, compression and random numbers, with Java's |
| `cache530`* | Every file of the cache |
| `config530`* | Every field of every config type |
| `assets530`* | Every model, animation, sprite and texture, and the fonts |
| `sound530`* | Every sound effect and song, as samples |
| `ui530`*, `ui530-hd`* | Shapes, sprites and text, by pixel |
| `interfaces530`*, `interfaces530-hd`* | The login screen and other interfaces, with their scripts |
| `scene530`*, `scene530-hd`* | Three scenes from twelve views, by pixel |
| `game530`*, `game530-hd`* | The same in the game's window: maps, menus and what each choice sends, and a recorded stream of server packets with logins, walking, chat, music and a change of map |
| `mapfont`* | The world map's letters |
| `core`, `streams`, `textureops`, `download`, `network`, `platform` | What the comparisons don't reach |
| `damage`*, `damage-packets`*, `damage-play`* | Damaged cache files, damaged packets, and playing with both: nothing may get as far as the checks of `RT4_CHECKED` |
| `smaa`, `hud`, `fsr` | The additions of this client |

The HD results and the world map's letters hold only for the graphics driver and the computer that made them.
After a new driver, make them again with the Java client, never with this one.

Beside those:

- `tools/smoke.py <build>` starts the real client and waits for the login screen; `--empty` starts without a
  cache, so that all is downloaded.
- `-DRT4_FIND_OVERFLOWS=ON` reports every `int` that overflows, once for each place, and fails the test it happens
  in. `RT4_OVERFLOW_LOG=<file>` collects them, as when playing with it.
- `test_damage <cache> <seed> <rounds>` and `test_scene <cache> - --game [--hd] [--damage-cache <rarity>] --damage <seed> <sessions>`
  look further than the suite does, with other seeds. They have no network, and open no web pages.
- `-DRT4_HARDENED=ON` has the library's containers and plain arrays check their indexes, and stops where one is
  bad. It is the build to play with damaged files in; don't cut a run off, which looks like a crash.
- `-DRT4_CHECKED_HEAP=ON` finds memory used after it was freed, freed twice or overrun.
- `tools/measure.py <build>` measures time and memory, and compares two builds.
- `test_scene <cache> <results> [--hd] --time <frames>` measures how long each view of the scenes takes to draw.
- `-DRT4_FUNC_COVERAGE=ON` with `tools/func-coverage.py` lists the functions no test runs.
- `RT4_TRACE=<part of an error's name>`, or `*`, prints the stack for errors. `crash` and `terminate` do for
  those.
- `-Drt4.control=<file>` plays input from a file and takes pictures; `src/platform/TestControl.cpp` has the
  commands. `-Drt4.frameTimes=<file>` writes when each frame was done. `-DclientHomeOverride=<folder>/` keeps such a run away from your own settings.

## Where it differs from the Java client

**Additions**, off or without effect until chosen, except where noted:

- SMAA, texture detail, HUD scale, a frame limit (the display's rate by default) and smoothing of
  animations. They are kept as extra bytes at the end of the preferences file, which the Java client ignores.
- The enlarged SD picture, on by default.
- The F10 menu and the list of servers.
- Controllers.
- The console profile (`ConsoleProfile`, `MemoryMeter`, `NearModels`), only with `-Drt4.console`.

**Smaller in memory**, with the same pictures: arrays, ground tiles and tiles without spare room; what lies on the ground
only where something does; models made while a map loads are used again; and in SD the models that stand on the map are
packed once it is loaded (`SoftwareModel::pack`), after which they can only be rendered; `unpacked` gives a copy for
anything else. SD's pictures in interfaces keep a palette (`SoftwareSprite::withPalette`).

**Mended**, because the original was wrong:

- Creating an account and changing worlds failed one time in 14. *
- An animation of only a part of the body could make people vanish. *
- SD: textured models without texture corners used those of the model drawn before. Small see-through ground
  textures shifted at the end of a row.
- News about a clan member while in no clan logged the player out.
- Closing an interface could leave some of its entries in an open menu, or fail. More than 100 areas to redraw
  failed.
- The second list of quick chat phrases was sorted by the wrong names.
- A sound with radius 0 divided by zero.
- Anti-aliasing asked for four times the samples it is named for, so that 2x and 4x could be the same.
- The world map skipped scenery outside the map by 2 bytes in place of 3.

The recorded results contain those marked * (changing worlds, not creating an account). So
`GlobalConfig::keepsMistakes` brings them back for the test that compares with the recordings, and only there.

**Kept**, although it is wrong, because the recorded results contain it: smaller mistakes in
`RawModel::copyOnTerrain`, path finding, `SeqType` and inserting in the bank.

**Left out:** the plugins, what only made sense on a web page, and answers about the client's own Java
classes. `ReflectionCheck` answers those as a client without them would.

## Not tried yet

- Linux and macOS, beyond keeping their paths in the build. SMAA needs OpenGL 3.3 with the old functions, which
  macOS doesn't have.
