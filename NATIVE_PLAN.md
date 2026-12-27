# Refactoring the client into native C++

*Steps 1 to 10 were finished on 2026-12-26; they are described as they were carried out. Part two, at the end, was finished the same day.*

**Goal:** code that reads as if it had been written in C++, with no Java runtime layer (`src/jvm`), and a client that plays, looks and sounds the same as now. No new features along the way.

## What is Java about it today
- About 114,000 lines in `src/rt4`, one flat folder with one file pair per Java class. No unfinished stubs are left.
- Every object is shared and reference counted (`jvm::Ref`, about 6,300 uses in 565 files). Each count is atomic, which already showed up in the drawing cost.
- Every array is a shared heap object (`JArray`, about 5,800 uses); 2D arrays are arrays of those.
- Text is the game's own `JagString` (about 3,400 uses). State is mostly global: roughly 2,100 non-constant static fields.
- Null and bounds errors throw Java exceptions, and some code relies on catching them.

## What it becomes
- **Ownership:** plain values and `std::unique_ptr` by default, raw pointers for "looks at, doesn't own", and `std::shared_ptr` only where lifetime is truly shared (caches, audio).
- **Arrays:** `std::vector` and `std::array`; map grids become one flat block with an `at(level, x, z)`.
- **Text:** `std::string` holding the game's own character set, converted only at the edges (files, network, clipboard).
- **Lists and tables:** standard containers, except where the game depends on iteration order; those keep a small container of our own.
- **State:** a few objects (`World`, `Ui`, `Network`, `Renderer`, `Audio`) owned by one `Client` and passed in, instead of statics.
- **Errors:** checks before use. Exceptions only at the edges, where bad cache or network data is rejected.
- **Threads:** `std::thread`, mutexes and queues. The `SignLink` request system goes.
- **Folders:** `core`, `cache`, `config`, `audio`, `graphics`, `world`, `net`, `ui`, `script`, `gamepad`, `platform`.

## How: one area at a time, from the bottom up
Changing one type everywhere at once would touch 565 files with nothing to test in between. Instead each area is converted fully, with small adapters where it meets code still in the old style. The client builds and runs after every commit.

## Steps, each tested and committed separately
1. **Safety net.** *(Done)* A fresh count found 2,002 of 2,880 functions run by tests, and the world map and `Protocol` already covered. New: a test of the download queue against a server in memory (`test_download`), a check that the real client starts and reaches the login screen (`tools/smoke.py`), a build that finds memory errors (`-DRT4_CHECKED_HEAP=ON`), and speed and memory measurements (`tools/measure.py`). The 11 texture operations no texture uses get a test before step 6 changes them.
2. **Clear out.** *(Done)* Scripted tidying of all the code at once where it can be proved harmless: the compiled code must stay byte for byte the same (C++ type names, needless `this->` and `Class::`, notes of original names). Code that only makes sense in Java is gone (`BrowserControl`, `DeadClass`, the web page parts, placeholder types, the translator), text in the code reads as text, and the files are in folders. `LoadingBarAwt` turned out to draw the first loading bar and stays.
3. **Core.** *(Done)* Text, byte buffers, containers, random numbers, and the adapters. Different from the plan: the shared `Ref` and `Array` stay, as types of the project's own, and only code rewritten by hand takes them as const references. Changing every parameter by script was too likely to cause lifetime bugs.
4. **Cache and config.** *(Done)* Archives, downloads, and the item, NPC, object and other config types. Still in the old style: `Preferences`, `GlobalJsonConfig`, `Inv` and `Js5Index`.
5. **Audio.** *(Done)* Decoders, synth, MIDI and mixer. A new test (`test_streams`) compares the mixer with the code before in 40,000 random plays. Meant to differ: only the audio thread mixes now, a finished effect leaves the queue of 50 at once, and a sound with radius 0 plays at full volume where it stands instead of dividing by zero. Checked by tests and a short live session without errors; nobody has listened to it yet.
6. **Graphics.** *(Done)* Models, textures, sprites, fonts, and both renderers. Models and the software renderer were compared with the code before on 2.6 million and 87,000 random cases. Drawing the test scenes takes 13–20% less time than before the refactoring; the bare HD scene measured between 1% and 22% less. Two mistakes of the original are gone in SD: textured models without texture corners used those of the model drawn before, and small see-through ground textures shifted at the end of a row. Checked with the memory-error build and short live sessions in SD and HD.
7. **World.** *(Done)* Scene, map loading, collision, path finding, players and NPCs, effects, objects, the camera, and the animation frames left from step 6. Movement, bodies in SD and the camera were compared with the code before on random cases, without a difference. The test scenes take 19–27% less time than before the refactoring. Checked with the memory-error build and short live sessions in SD and HD. Kept on purpose, because the expected results contain it: an animation of only a part of the body can make players vanish, as in the original. Checked by reading only: attaching an object to a player (SD). Left for step 9 with the world map: `MapElementList` and `MapChunk`.
8. **Network and login.** *(Done)* One function per packet, in tables; friends, ignores, clan and chat as lists of their own; the game loop; connections, login, new accounts and the list of worlds. `SignLink`, the thread that worked on request, is gone. Random packets (80,000) and random input (180,000 cycles) gave the same as before. A new test (`test_network`) covers failing connections, new accounts and the order of the worlds. Meant to differ: news about a clan member while in no clan is ignored instead of logging the user out. Not tried: full screen on a real display.
9. **Interfaces and scripts.** *(Done)* The script instructions are tables of small handlers; the drawing of interfaces, dragging, the menu of options, components, the world map, the minimap, item search, cheats, the exchange offers and the F10 menu are rewritten and split by what they do. Compared with the code before on random frames, random world map views, 235 pictures of the F10 menu and 108 searches. Live sessions in SD and HD, with the world map and the F10 menu opened, and the memory-error build found nothing. The test scenes take 26–34% less time than before the refactoring. Meant to differ:
   - When an interface closes, all its entries leave an open menu. The original could skip some, or fail.
   - More than 100 areas of the screen to redraw no longer fails.
   - Resizable SD no longer loads every interface each frame.
   - The world map skips scenery outside the map by its real 3 bytes, where the original skipped 2.
   - Searching the second list of quick chat phrases sorts them by name. The original looked up the wrong names, so their order was off.
   - The `::mm` cheat no longer releases the scene's models.

   Not covered by a comparison: the cheats (three tried live) and the rows of the F10 menu that only HD can use (HUD scale tried live).
10. **Finish.** *(Done)* `src/jvm` and the stand-ins for Java's window, sound and network classes are gone. The client is split into archives, loading, caches and the game loop, and the last translated files of config, cache and scripts are rewritten. [DESIGN.md](DESIGN.md) replaces the porting documents. The code is now 61,000 lines, down from 114,000.

   Different from the plan: the state is not gathered into one `Client` object. Each part keeps its own, as static members or private to its file. 559 lines in the headers still declare shared changeable state, down from 2,116.

   Checked with the whole test suite, the memory-error build, a start with an empty cache (22,014 downloads, none wrong) and live sessions in SD and HD with every way of switching between them but full screen, the inventory, bank, quick chat, world map and F10 menu. The test scenes take 23–31% less time than before the refactoring. Meant to differ:
   - Creating an account no longer fails one time in 14. Changing worlds still did when this step ended; that, and people vanishing in step 7's note, were mended afterwards.
   - A `config.json` with a mistake in it is reported as such, not as missing.
   - Closing the window no longer holds it up for as much as 5 seconds.

   Full screen was tried afterwards on a 2560 x 1440, 120 Hz display, at that size and at 800 x 600, and left again. SD holds 120 frames a second; HD makes 90 to 98 in a window and in full screen, held back by the processor. (Since then: 180 or more in a 1600 x 900 window and about 145 in full screen, without a limit; see "Drawing speed" in `DESIGN.md`.) The mouse wheel was tried with made-up turns only.

## How I'll know nothing broke
- The Java comparison files stay as they are. Test code may change to call the new code, but **an expected result is never regenerated to make a step pass**.
- Both suites run before each commit. Steps 4 to 10 also get a live session on the server copy, never your real server.
- The memory-error build runs after each area. Our compiler has no address checker on Windows, so it uses a checking heap of our own.
- A step that makes frames slower isn't finished.

## Risks
- **Lifetime bugs are the biggest one.** Reference counting hides who owns what, so objects used after they are freed can appear. Owners are written down per area before converting it.
- **Integer overflow:** the game relies on Java's wrap-around in hashes, random numbers and drawing. The `-fwrapv` compiler flag stays, and exact-width integers stay where they matter.
- **Losing the line-by-line match with Java:** later bugs get harder to compare against the original. I'd tag the last matching commit and keep `java_src` and the comparison tools. The `// client!xx` notes leave the code; the tag keeps them.
- **It's a large job with little to see in the game.** It can stop after any step and still leave a working client, though stopping halfway leaves two styles side by side.

## Decided
- The code stays on C++11.
- Start now; gamepad fixes from trying the controller are made in the new code as they come.

# Part two: what the refactor left over

*Started on 2026-12-26. The steps carry on from the ten above.*

**Goal:** clear owners instead of shared references, flat map grids, less global state, and no reliance on `-fwrapv` or on caught null and bounds errors. The client plays, looks and sounds the same.

**Where it stood at the start:** `Ref` 1,738 uses, `Array` 1,146 (88 of them arrays of arrays, 56 in `world`), about 560 lines of changeable state in headers. Most of it is in `graphics`, `world`, `ui` and `config`.

### Steps, each tested and committed separately
11. **Measure.** *(Done)* `test_scene ... --time <frames>` now times its 36 views. Together they take 68.5 ms in SD and 41.2 ms in HD. Without null and bounds checks it is 2% less in SD and 6% less in HD; counting references without atomic operations changes nothing that can be told from noise. So steps 12 to 15 are about clear code, and speed only has to stay the same. What nested grids cost shows in step 12.
12. **Map grids.** *(Done)* What is left of arrays of arrays is a model's list of vertices for each bone, which have different lengths. The plan was: Heights, tiles, collision flags and the like become one flat block with `at(level, x, y)`. `world` first, then the 32 elsewhere.
13. **Arrays.** *(Done)* `Array` went from 1,146 uses to 484; those left are shared for the reasons in `DESIGN.md`: models, the bytes of files, the pixels of pictures. The plan was: `std::vector` or `std::array` where there is one owner, a plain view where code only looks. `graphics` first (418 uses), then `world`, `config`, and the rest. Models that share their vertices on purpose keep doing so, but say so.
14. **References.** *(Done)* `Ref` went from 1,738 uses to 1,161; `DESIGN.md` says who owns what, and why the rest is shared. The plan was: Write down who owns what in each folder, then convert it: `graphics`, `world`, `ui`, `config`, `audio`, `cache`, then the small ones. `Ref` stays only where lifetime is truly shared, such as caches and work handed to other threads, with the reason noted.
15. **Global state.** *(Done)* `Client` owns one object of each kind, and whatever needs the client is handed it: functions take a `Client&` first, and objects that live as long as the client or need it all the time keep it as `client_`. There is no way to ask for it from anywhere else. About 990 functions take it, 110 classes keep it. What only one source file knows is in its class's `Hidden`. Frames take as long as before the step. `platform` and `core` keep what belongs to the whole program: the window system, OpenGL's functions, the clock, the chosen language and the error log; so do the lock and the stereo flag of the sound thread and the folder of the user's files. The plan was: Group it into objects owned by one `Client` and passed in: `world`, `ui`, `net`, `graphics`, then settings. Fixed text (107 lines in `LocalizedText`) becomes one table that is loaded once.
16. **Overflow.** *(Done)* `-DRT4_FIND_OVERFLOWS=ON` reports overflows and fails the tests they happen in. It found 69 places in 13 files in the tests, and one more, the angle of the cutscene camera, only in live play. Those, and what reading by hand added (scripts, sound filters, clicking on the ground, far-away arrows on the minimap), are `Wrapping` numbers now, and `-fwrapv` is gone. The plan was: Build with a detector that reports every overflow, run all tests and a live session, and mark each place that needs wrapping with helpers in `core/Arithmetic.h`. Read the hash, random, cipher, sound and drawing code by hand, too. When the detector finds nothing more, remove `-fwrapv`, in a commit of its own so that it is easy to take back. The detector build then stays as a regular check, run like the memory-error build.
17. **Checks.** *(Done)* What reads the cache and the packets now turns bad data down itself. New tests play with damaged packets (`test_scene --damage`) and damaged caches (`--damage-cache`), and read damaged files (`test_damage`); a build with `-DRT4_HARDENED=ON` checks the library's containers as well. They found, among others, an interface open inside itself, items and textures made of each other, and a Vorbis header that was trusted throughout. No check is set off any more in SD, HD, or the files. Without `RT4_CHECKED` drawing takes 2 to 3% less time, about as much as the measurements vary. What people play now goes without them (`RT4_CHECKED` is off by default); the builds for tests keep them. Live sessions in SD and HD went well without them. The plan was: Go through the 19 files that catch these errors. Bad cache and network data gets rejected where it is read, so nothing further in depends on catching a null or a bad index. Then feed the client damaged cache files and random packets, with the checks on, until none is ever set off. Then try the build people play without `RT4_CHECKED`, in a commit of its own, and measure what it gains. A build with the checks stays for the tests, run like the memory-error build.
18. **Finish.** *(Done)* `DESIGN.md` and `README.md` are up to date. Measured one after the other on the same computer, the 36 views take 64.0 ms in SD against 67.0 ms at step 11, and 51.4 ms in HD against 54.6 ms.

    | | Step 11 | Now |
    |---|---|---|
    | `Ref` | 1,738 | 1,100 |
    | `Array` | 1,146 | 468 |
    | Arrays of arrays | 88 | 4 |
    | Lines of code | 62,113 | 64,535 |

    There is more code because functions are handed what they used to take from anywhere, and because damaged data is turned down where it is read.

    More runs on damaged data, and reading after them, found six places that step 17 had missed. Five needed damaged files: the numbers of body parts in a `bas` type, which wrote outside their array; a picture in a texture that can't be read, or is taller than wide; too many letters in the chat's codes; an archive without names; and pictures of the title screen and the menu that are missing. The sixth is the body part that a projectile leaves from, a number the server sends. No build had checked plain arrays, so the hardened one does now.

### Staying safe
- Expected results are never regenerated. Every commit passes the 30 tests and the start-up check.
- The memory-error build runs after each folder, and each step gets a live session in SD and HD on the server copy.
- Rewritten drawing, movement and sound code is compared with the code before it on random cases, as in part one.
- A step that makes frames slower isn't finished.

### Risks
- **Use after free** is the biggest: steps 13 and 14 remove what prevents it today. Hence one folder at a time, owners first.
- **A missed overflow** could show up as a rare, odd bug once `-fwrapv` is gone, since the compiler may then assume it never happens. The detector only sees code that runs, so what the tests and live sessions don't reach is read by hand before the flag goes.
- **Without the checks**, a missed bug can damage memory or crash instead of giving an error that is handled, and the data comes from a server. If the damaged data still sets checks off that can't be settled, they stay on in what people play, and I say which.
- It is large, with little to see in the game. It can stop after any step.

### Decided
- `-fwrapv` is removed, at the end of step 16.
- Building with Microsoft's compiler is not a priority, so no step covers it.
- The null and bounds checks are removed from what people play, if step 17 shows that it is safe.
