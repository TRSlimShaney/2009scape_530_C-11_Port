# RT4 client in C++11

A native C++11 version of the [2009scape](https://2009scape.org) game client (revision 530). It began as a
translation of the Java client in [`java_src/rt4-client-master`](java_src/rt4-client-master), a fork of
[Pazaz/RT4-Client](https://github.com/Pazaz/RT4-Client), and has been rewritten as C++ since. It behaves
as the Java client does: same protocol, same cache format, same picture in SD and HD. On top of that it has
controller support and a menu of its own.

This is an unofficial fan project. It is not affiliated with or endorsed by Jagex Ltd. RuneScape and
its assets belong to Jagex.

## Status

The whole client works. It is checked by running the same inputs through the Java client and comparing the
results: cache and asset decoding, sound, interfaces, scenes in SD and HD, and the network protocol.

- [DESIGN.md](DESIGN.md): how the code is built, the tests, and where it differs from the Java client
- [GAMEPAD_PLAN.md](GAMEPAD_PLAN.md) and [NATIVE_PLAN.md](NATIVE_PLAN.md): how the controller support and the
  native code were made

The Java client's plugins are not supported.

## Building

Development is done on Windows. The build has paths for Linux and macOS, but they are not regularly
tested.

You need Python 3, and on Windows a POSIX shell such as Git Bash for the SDL2 download script. CMake,
Ninja and the compiler (clang, through zig) are installed from PyPI into `.venv`, where the toolchain
file looks for them.

Windows, in Git Bash:

```sh
python -m venv .venv
.venv/Scripts/python -m pip install cmake ninja ziglang
sh tools/fetch-sdl2.sh
export PATH="$PWD/.venv/Scripts:$PATH"
cmake -S . -B build-rel -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-rel
```

On Linux and macOS, install SDL2 from your package manager instead of running `fetch-sdl2.sh`.

## Running

```sh
build-rel/rt4
```

The client reads an optional `config.json` from the working directory. **Without one it connects to
2009scape's test server**, `test.2009scape.org`. To use a server of your own:

```json
{"ip_management": "127.0.0.1", "server_port": 43593, "world": 1, "wl_port": 43600}
```

The client connects to port `server_port` + `world`. Options are passed as
`-Dkey=value`; for example, `-DclientHomeOverride=<dir>/` sets where the client keeps its cache and
preferences.

### Anti-aliasing

High detail has the original client's multisampling (Graphics Options, Anti-aliasing) and, as an addition
of this port, SMAA. SMAA is off by default. Choose it in Graphics Options, under SMAA, or type
`::smaa high` in the chat box; either way it is saved. The settings are `off`, `low`, `medium`, `high`
and `ultra`. `"smaa": "high"` in `config.json` sets what is used until one is chosen in the game. SMAA
smooths the 3D view only, not text or interfaces, and needs OpenGL 3.3.

Multisampling takes as many samples as its name says, 2 or 4. The original asked for 8 and 16.

Press F10 on any screen for the settings of the picture and of the port. Display has the display mode, the window's
size, brightness, the SD picture's size, the HUD's scale and a frame rate limit; Graphics has render distance, fog,
anti-aliasing, textures, light, water and shadows; Scene has levels, roofs, the ground and animations. All of the
game's own Graphics Options are among them. Beside those are a MIDI device for the music, the camera's keys, the server and the
gamepad. With WASD as camera keys these letters turn the camera, as the arrows still do, and the chat line takes letters only after
a click on it: until Enter, Esc or a click on something else. The arrows, Enter and Esc or the mouse work it, and what you choose is saved. The limit is the display's refresh rate until you choose
one; `-DclientFps=<n>` goes over it.

### Servers

The client connects to the server in `config.json`, or without one to 2009scape's test server. To play on
another, press F10 and choose Server, then Add a server, and give its address and port. The port is the one
the server listens on: 43594 plus its world number, so 43595 for world 1. Enter on a server uses it, Right
changes or removes it. The game loads from its server as it starts, so a change needs a restart, which the
menu offers. F10 also works while the client can't connect.

The list is kept in `servers.txt` beside the preferences, a line for each: `address:port name`, with a `*`
before the one in use.

### Standard detail on a large screen

Standard detail is a picture of 765 x 503 pixels. The client enlarges it to the window, keeping its shape,
with sharp-bilinear scaling: pixels stay sharp and even at any size. SD picture in the F10 menu switches
between that and the original size.

"Standard detail, resizable" under Display, Display mode, instead draws as many pixels as the window has, with the interfaces of
a resizable window, and keeps that for the next start. It is still drawn by the processor, so a large window takes longer.
The title screen stays as it is, enlarged. Choosing standard or high detail in the game's own options leaves this mode.

### HUD scale

With a resizable window, of either detail, or a full screen one, HUD scale in the F10 menu enlarges the interfaces and
text, from 110% up to what the window has room for: 175% at 1600 x 900. The 3D scene keeps the window's full
detail. Sprites and text are drawn with sharp-bilinear filtering. In a smaller window a saved scale is reduced
to what fits.

### Gamepad

Any controller SDL knows works, and can be plugged in at any time. The left stick walks, a step at a time to the
next tile where it points, and opens the doors and gates it walks into; RT switches running on and off. What is
near and ahead is marked as the target: A does its first action, X lists all of them, LB and RB switch to
another, and B stops using an item or a spell. Clicking the left stick
switches it to the sky cursor and back: it then moves a marker over the ground, up to 15 tiles away, and the
camera follows that. A does what is at the marker, or walks there, and B brings it back to you. While you are busy, what
you choose with it is queued, up to 8 things, and done in turn: hold A to do it now instead, hold B to take the
last one back, and longer for all of them. F10, Gamepad turns opening doors and the queue off (`openDoors=off`, `actionQueue=off` in
`gamepad.txt` beside the preferences). The sky cursor moves freely; with Gamepad, Cursor snap (`cursorSnap=on`) it
slows down over what can be used and settles on it when you let go. On 2009scape's public servers both are always off, whatever is set: there
the port does one action for one press. The bare IP address of one counts, too: a server that isn't on your own
network is looked up beside theirs, and until that is known, or if it can't be, both are off. Y goes to your items and back. In those, and
in dialogues, banks, shops and the login screen, the left stick or the D-pad moves from one thing to the next,
A uses it, X lists its options, the right stick scrolls and B closes. Hold A on an item and move to carry it to
another place. Hold LT and point the left stick to open another side tab; LT with the D-pad, on an item or a
spell, puts it on the D-pad for use from the world. An item or a spell being used goes on to what the world's target is; B stops that. View opens the world map (left stick moves it, LB and RB
zoom), and held, a keyboard for the chat; Y opens that keyboard in windows and at the login screen, and it comes
by itself when an amount, a name or the login is asked for. F10 (or Menu), Gamepad: the left stick's two ways, the camera,
the dead zone, vibration when hurt, and which button does what. In the world, the right stick turns and tilts the
camera, and clicked faces north; Menu opens the F10 menu, where the D-pad or the left stick, A and B do what
the arrows, Enter and Esc do.

### Animation smoothing

The client blends every animation between its frames. Animation smoothing in the F10 menu can leave that to
the animations the game's data marks for it ("Game's own"), or turn it off, so that all step from frame to
frame. Where a sail or a wheel starts its loop over it turns on, rather than back as in the original, and
arms no longer whirl around where the data writes the same pose in another way (firing a pot, for one). The
`::tween` command still switches between the first two, until the client closes.

### Render distance

How far the scene is drawn, in tiles; F10, Graphics. It changes at once.

| | Normal | Reduced | Near | Tiny |
|---|---|---|---|---|
| High detail | 56 | 36 | 26 | 20 |
| Standard detail | 25 | 21 | 18 | 15 |

In high detail the fog moves closer with it. Distance fog, below it, turns all fog off; where the scene ends can
then be seen. Area fog is the game's own Fog option, which only makes the fog thicker in some places.

### Console profile

`-Drt4.console` starts the client as it could run on an original Xbox or a Wii: high detail cut down (near render
distance, small textures, no shadows, high lighting or water, no vertex programs), 20 frames a second, and a picture of
640 x 480. The window can have any size; it shows that picture enlarged. Your own settings are neither used for the
picture nor changed.

Beside the frame rate it shows the memory a console would need, and prints it every ten seconds: the client's own
objects, textures, models and the screen, against the 54 MB that are left of the Xbox's 64 when about 10 are taken
off for the system and the program. The computer's graphics driver, SDL and other libraries are not counted.

Widescreen, in the F10 menu under Display, is anamorphic: the picture keeps its 640 x 480 pixels, but is laid out for a
television that stretches it to 16:9, as the window then does. It is kept in `console.txt` beside the preferences. The other settings are in `console_sd_preferences.dat` or `console_hd_preferences.dat` there, and a computer's stay as they are. Instead of a frame rate limit there is a frame target: 20 frames a second with a farther view (near), which is how a console starts, or 30 with a nearer one (tiny). Standard detail starts with the high detail textures, with shadows under people and animals, and with what lies on the ground, such as grass and stones, in lighter models that all of a kind share. Render distance, under Graphics, can still be changed on its own.

`-Drt4.console=sd` does the same with standard detail, for a PlayStation 2: 25 MB, which is its 32 less about 7. The
game's picture has the 512 x 448 pixels that a PlayStation 2 sends to the television, with the interfaces laid out for them
(`NativeLayout`), and with Widescreen too. The minimap shows while the right stick's button is held, or always, as the F10
menu says under Display; without a controller it is always there. The login screen is still SD's 765 x 503, or 894 x 503 with
Widescreen, made smaller. `-Drt4.native` draws it all as the PlayStation 2's graphics chip does (`ChipPainter`).

On the PlayStation 2 itself the edges in the world are smoothed (`ps2/client/Smooth.cpp`): the graphics chip looks at the
finished scene, and mixes each pixel that differs much from those around it with them. Smooth edges, in the same menu, turns it
off. The interfaces are drawn afterwards and stay sharp.

Its interfaces are those of a resizable window: the scene fills the whole picture, and the chat, the minimap and the tabs lie
over it (`ConsoleProfile::hasLargeView`). `-Drt4.sdView=small` beside it gives SD's usual ones around a small scene, without
widescreen.

The letters of the high detail profile are smoothed when they are made smaller, without a shader, which the Wii lacks.

To save memory both read packed files from the disk again instead of keeping them, and give back the menu's font when
the menu is closed. SD also has no second copy of the picture and none of HD's noise tables.

Both do everything on one thread but the sound, as a console with one processor would: the window, the game, the disk and
the network take turns. `-Drt4.oneThread=off` gives them the computer's threads back, and `-Drt4.oneThread` turns it on
without a console profile. The game stands still while it connects to a server, and while the window is
dragged.

After the login the game starts at once: the button of the welcome screen is pressed for you (`WelcomeScreen`).
With `sd`, a controller's buttons have a PlayStation's names and shapes.
The title screen has no Quit and no choice of standard or high detail, and the graphics options leave out what can't be used (`ConsoleMenus`).
To log out, choose Log out in the F10 menu, which a controller's menu button opens; the game's own button for it isn't there.
The world map's button shows which of the controller's opens it.
While a map loads, a small box says so; after 0.4 seconds the picture darkens behind a larger one with a bar (`MapLoadingScreen`).

Only the objects near the camera have models there (`NearModels`). The others are made, 8 x 8 tiles at a time, as the
camera comes nearer, and dropped again behind it. HD's models have their vertices and indices in smaller formats. Every five seconds what isn't in use is dropped (`Caches::keepSmall`). Of the groups that the archives have unpacked, only the last eight are kept.
In a crowd that takes more memory than there is, only the nearest players are drawn, and always those who have to do with
you: who you fight, follow or trade with, and who does with you (`PlayerLimit`). The others stay on the minimap. Of
several players at exactly the same place only one is drawn, and none of whom a tenth or less can be seen behind other
people and things (`PlayerSight`), unless they have to do with you.
When memory still runs out with the fewest players, NPCs take turns (`NpcLimit`), a kind at a time, because all of a kind
share one model and its animations: the nearest kinds and those you fight or talk to are always drawn, the others for four
seconds each. Those that wait stay on the minimap.
While there is hardly any memory left, whoever is new isn't drawn until the limits have made room, unless they have to do
with you (`MemoryMeter::hasRoomForModel`).
People and animals have simpler models (`SimpleModels`): close by without what would hardly be missed, about a third of
the triangles, and far from the camera with about half of them. You and those who have to do with you never have the
second kind. Things that stand by themselves have one, too, but not walls, roofs and what else goes on in its neighbours.
SD's minimap is kept in 16-bit colors (`SmallPicture`).
The ground is kept as the heights and colors of its corners; its triangles are made as it is drawn (`GroundTile::mesh`).
Animations stay packed as in the files, and a frame is unpacked when it is shown (`AnimFrameset`), in every build.
A console also keeps only the frames of the animations that were shown, as a rule a tenth of their sets.
The samples of the music's instruments have 4 bits each on a console, at their full rate, in the blocks that a PlayStation 2's
sound chip plays (`PackedSamples`): 57% of the size. `-Drt4.samples=whole` keeps them as they were, to compare by ear.
Where there is such a chip, it plays the notes by itself, and only sound effects are mixed (`SoundChip`). `rt4-media` makes a
second set of samples for that, whose loops have whole blocks. If it has no room for a sound, that one is mixed as before.
The small things that were read last from the files made ahead stay in 512 KB of memory (`RecentThings`), or a crowd's bodies
would be read from the drive over and over again.
SD's textures have one byte for each pixel and a palette of up to 256 colors of their own (`Texels`), a third of the size.
Most have no more colors than that; the others look the same but for a few shades.
SD's scene isn't filled in as it is drawn, but listed (`TriangleList`): the triangles in their order, with all that is needed
to fill them, 64 KB at a time. A PlayStation 2 can give such a list to its graphics chip; here `Rasteriser` fills it in, and
the picture is the same. How many there are is printed with the memory.
`-Drt4.chip` fills it as that chip would (`ChipFiller`), to see how it looks
there: colors are mixed as red, green and blue, and textures are right at every pixel.
`-Drt4.depth` is a trial of more than that: whole models are handed over, as to a PlayStation 2's vector unit, and a depth for
each pixel tells what is in front, so that the processor neither turns nor sorts their triangles. In a crowd's fight that
halves its time for the scene. The ground leaves no depth, so that what lies on it is always seen, and what is see-through
comes after all else up to the next piece of ground, which may hide it. Figures that stand in each other look different: the nearer part of each is seen, not the one drawn last.
With it, `::savescene` writes the scene to a file (`SceneSaver`), which a test program for a real PlayStation 2 draws: see `ps2/README.md`.
The world map takes less in every build: its files are read bit by bit (`Js5GroupReader`), not 10 MB at once, and its tiles are stored in as few bits as they need (`PackedTiles`).

### Files made ahead for a console

`rt4-media <folder with main_file_cache.dat2>` does ahead of the game what a console would take too long for, and keeps it as
`console_media.dat` and `console_media.idx` beside the game's files, to be copied to the console's hard drive with them
(`MediaFiles`). It takes about half a minute on a PC, and the files have about 230 MB: the unpacked game files, the models and
the simpler ones, the sounds, the textures for SD in every brightness and for HD, and tables. Run again after the game's
files have changed, it makes only what is out of date, and says how much space the old things still take.

Without them, or where something is missing, damaged or out of date, a client with a console profile makes it itself and
keeps it for the next time. A client without a console profile doesn't use them.

A hard drive takes some ten milliseconds to get anywhere, however little it reads there. So what the objects in a block of
8 x 8 tiles are made of is also kept in one piece, and so are the types and sizes of all objects in a square of the map, for
loading it and for the minimap (`PlaceFiles`), so that a model is only read when something near the player needs it, in `console_places.dat` and `console_places.idx`. The maps are locked, and only a server
has their keys, so `rt4-media` needs its file with them to make these packs for the whole world:

    rt4-media <folder with main_file_cache.dat2> <the server's data/configs/xteas.json>

That takes some thirty seconds more and gives 340 MB. It lists the map squares for which there is no key or a wrong one. Without
the keys, or for those squares, the game writes the packs itself on the first visit to a place.
Groups that were sound once aren't read to the end again at every start.

`rt4-media` packs all this with zstd (`Packing`), to a third of the size; its level is set in `src/media/main.cpp`. The files
of the world map stay as they are, because parts of them are read. What the game makes itself it keeps unpacked, since
packing takes over a megabyte of memory. Unpacking takes about 160 KB.

These can't be made ahead: what depends on a player's clothes and colors, the light on scenery, which depends on the ground
and on what stands beside it. The numbers are in the byte order of a PC, so a Wii will need files that were made for it. When the way in which something is made changes,
raise its number in `formatOf` in `MediaFiles.cpp`, or the old things stay in use.

### MIDI device

Music played by, in the F10 menu, sends the music to a MIDI device of the computer, such as the Microsoft GS
synthesizer, VirtualMIDISynth or a hardware one, instead of playing it with the game's instruments. The volume
slider still works, and sound effects stay as they are. Most songs use the standard instruments; about one in
eleven has some of the game's own, for which the device plays its nearest. If the device can't be opened, the
game's instruments play. The choice is kept in `midi.txt` beside the preferences. Windows only.

### Texture detail

High detail's textures are 64 or 128 pixels wide. Texture detail, in the F10 menu, makes them 2 or 4 times
that with FSR, which sharpens what is close to the camera; what is further away looks the same. It is off
by default.

The processor makes all the textures once, on the loading screen or while you play if you choose it in the
game. They are kept in the `textures` folder beside the preferences (about 50 MB at 2x, 130 MB at 4x) and
only read after that. The folder can be deleted at any time.

`tools/js5server.py` serves a local copy of a revision 530 cache, enough to reach the login screen
offline:

```sh
python tools/js5server.py <cache dir>
```

## Tests

```sh
cmake -S . -B build-test -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DRT4_CHECKED=ON
cmake --build build-test
ctest --test-dir build-test --output-on-failure
```

`RT4_CHECKED` reports null references and indexes outside an array, which the build to play with leaves out.

A fresh clone runs the tests that need no game data. The rest compare against the Java client using a
revision 530 cache in `testdata/cache530` and golden files written by the scripts in
`tools/java-oracle`. The cache is not included in this repository.

Three more checks help when changing the code (the first and last need the local cache):

- `python tools/smoke.py <build folder>` starts the client against a file server on your computer and
  checks that it reaches the login screen.
- A build configured with `-DRT4_CHECKED_HEAP=ON` stops at the first use of freed memory, double free
  or overrun.
- `python tools/measure.py <build folder>` times the heavier tests and their memory, and compares two
  builds with `--save` and `--against`.

## Layout

| Path | Contents |
|---|---|
| `src/client` | The main loop, start-up and window |
| `src/cache`, `src/config` | The game's files and downloads; items, characters, objects and settings |
| `src/graphics`, `src/audio` | Models, textures and the two renderers; music and sound effects |
| `src/world`, `src/net` | The scene and everyone in it; login and the server's packets |
| `src/ui`, `src/script`, `src/gamepad` | Interfaces, menus and maps; interface scripts; controller support |
| `src/core` | Text, byte buffers, containers and small helpers |
| `src/platform` | Window, input, audio, sockets and OpenGL, on SDL2 |
| `java_src` | The original Java client, without its sample plugins (`plugin-playground`) |
| `tools/java-oracle` | Runs the Java client to produce the golden files |
| `tests` | Tests and the golden files that contain no game data |
| `third_party` | zlib, zstd, stb_truetype and SMAA |

## License

This client is a derivative of the Java client and is licensed under the same terms, the
[GNU Affero General Public License v3](LICENSE). Third-party code keeps its own license: see
`third_party/zlib/LICENSE`, `third_party/zstd/LICENSE`, `third_party/smaa/LICENSE.txt` and the notice in
`third_party/stb/stb_truetype.h`. The license covers the
code only and grants no rights to Jagex's trademarks or game assets.
