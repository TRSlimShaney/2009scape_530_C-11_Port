# The client on a PlayStation 2

`game/` is the whole client for the console: SD's picture with the interfaces laid out for a television, sound, controllers, and a connection through the network adapter. It runs in PCSX2 and on a real console from a USB stick; there, without a network so far.

What it needs:

1. `bash ps2/game/build.sh <folder>` makes `rt4.elf`. Its first lines say what has to be there for that.
2. A folder with the game's files, as the client on a PC has them: `cache/runescape/` and `config.json`, whose `ip_management` is the server. A number is better there than a name.
3. The files for consoles in the same cache: `rt4-media <cache/runescape> <the server's xteas.json>` makes them, once (see "Files made ahead for a console" in the main README). Without them the console has too little memory.
4. All of it is about 750 MB. It goes to a USB stick with FAT32, as the folder `rt4`, or on the console's hard drive, as `rt4` in the partition `__common`, or into a partition `+RT4`. `rt4.elf` may be in the same folder or anywhere else; it is started with uLaunchELF, for example.

The router gives the console its address, which takes about ten seconds. `network.txt` beside `config.json` can give it one instead:

    address=192.168.0.50
    mask=255.255.255.0
    gateway=192.168.0.1
    names=192.168.0.1

Without a network, or if the server doesn't answer, the title screen comes up all the same after a while, from what is on the drive. Logging in says then that it can't connect.

The title waits for the Start button, once, and then shows what to log in with. Behind it is a flight over a part of the world, as in high detail; the menu's "Login screen" (Display) brings back the picture with the flames, which is there a few seconds sooner.

If the client has to stop, it says why on the screen. If it stands still, the screen shows after about ten seconds to half a minute where each thread is, and the same goes to `freeze.txt` beside the game's files, if the drive still answers.

Getting to a place in a large file on a FAT32 stick means going through all of its clusters before that, which took a tenth of a second and more for each read on a stick with clusters of 4 KB. So the large files are read straight from where they are on the stick, by a small module for the console's second processor (`game/Straight.c`). If that can't be done, they are read as before.

For tests, `PROFILE=1 bash ps2/game/build.sh <folder>` makes one that prints, about every ten seconds, where the processor was (`game/profile.py` reads that from PCSX2's log), and types what `typed.txt` in the game's folder says, such as `60 ::tele 3213 3428` in the 60th second. `70 set distance 2` changes a setting there, and `75 measure 8 <name>` turns the camera once around in eight seconds and prints how busy the processor was (`game/Typing.cpp` has the names). With `slow.txt` there, such as `3000 700`, each read takes as many microseconds longer and has only so many KB a second, and is printed; `1 1` only prints them.

What is different from the PC, by file:

- `game/Drive.cpp` keeps five files open at most, and opens the others again when they are wanted.
- `game/ChipPlayer.cpp` has the sound chip play the notes of the music, with the samples in the chip's own 2 MB of memory. `game/Chip.c` is the program for that on the second processor: it gets what each of the 48 voices has to do, and when, and does it an even time later. With an empty file `mixed-music.txt` beside `config.json`, the main processor mixes the music as before, to compare the two by ear; that takes about 6 % of its time more.
- `game/Ticks.cpp` has the timer that wakes the other threads, and the order of the threads: the controller, the sound, connections, and last the game.
- `game/Internet.cpp` starts the kit's TCP/IP and has its receiving thread pause when its places are full; without that the game stood still for good.
- `game/Heap.cpp` is the memory for `malloc`. With the kit's own, a few maps left too many holes.
- `client/Screen.cpp`, `Chain.cpp` and `Live.cpp` send the picture to the graphics chip and vector unit 1; the sections below have more about that.

# A test program for a PlayStation 2

It draws one scene of the game, as the client saved it, by way of vector unit 1 and with a depth for each pixel, and shows how
long that takes. It is not the client: nothing moves, and only this part of a frame is measured.

1. Start the client with `-Drt4.console=sd -Drt4.depth` and type `::savescene` where there is something to see. The scene
   goes to `scene.rt4s` in the working folder, and beside it, as `scene.rt4s.ppm`, how the client drew it. It has things
   from the game's files, so it stays out of the repository, and so does a program with it inside.
2. `sh ps2/build.sh scene.rt4s build-ps2` makes `scene-test.elf`. What it needs is at the top of that file. With a compiler
   for the PC, `Pretend.cpp` first runs the vector unit's programs there and draws `pretend.ppm`, which should look the same.
3. Start `scene-test.elf` on the console, from a USB stick for example. It needs no other file. It draws the scene over and
   over for about a minute, and then shows it, darker, with the results.

Each line is one way to draw a hundred frames: how long the processor prepares one, and how long it takes from handing it
over until the graphics chip has filled the last triangle.

1. As the test was at first. On a real console a town stopped in the middle of a picture with that: the chip took nothing
   more until it was reset. The next three are there to find out why.
2. The same after the chip and all that leads to it were reset, so without what the program before this one left there.
3. The processor asks far less often whether the picture is finished.
4. The vector unit only gets a batch when the chip has all of the one before.
5. The chip may only touch one pixel. What is left is the vector unit and the way to the chip.
6. Only the figures that move.
7. Without the models that reach out of what the chip knows: what those cost. The processor only cuts off those of their
   triangles that are in a batch which does reach out, and leaves out the batches beside the picture.
8. The vector unit does its work, but sends nothing to the chip.

A way that stops shows the frame and the place in its chain (the numbers of the hardware are below: the unit's input, its DMA
channel, the way to the chip, the chip, the unit's state, and the tag that was being sent). Then all is reset for the next.

"Poses" is every animation that the client applied for this scene, with the client's own code (`src/graphics/Posing`): the
vertices are unpacked, moved and packed again. The results have to be the same as the client's; "wrong" counts those that
aren't. It is not part of the times above. Choosing the frames and unpacking them from their file isn't in it.

"By parts" is a faster way (`Parts`): the changes of the animation are put together in one matrix for each part of the model,
and vector unit 0 then turns each vertex once. The client rounds after each change, so that some vertices come out elsewhere,
by a few of the 128 units that a tile has. What `pretend` says about that on the PC is what the console should show, or
nearly: its vector unit rounds in its own way.

In `vu1.vsm` a triangle takes about 33 of the unit's cycles: it turns each corner once, and then joins them.
Triangles seen from behind are sent and turned, too, and only then left out.

## The client itself

`client/` runs the real client on the console, to see how long its logic and its interface take. It logs in to a server that is only a recording, stands in a crowd and in a fight, and shows the times. There is no sound: `client/Layer.cpp` has what the client needs of the system, and most of it does nothing. The clock is not a real one, so the client does the same on every computer: the check value of the console has to be the one of the PC.

`client/build.sh` tells how to build it. It makes two programs: `client-test.elf`, in which the game looks as if in slow motion, since each picture is 20 milliseconds or a little more of it, and `client-real-time.elf`, in which it goes as fast as it should and leaves out pictures. The times and the check value are those of the first. It runs the test on the PC first, which also finds out which parts of the game's files it needs; these go into the program.

A timer also looks about a thousand times a second at which function the console is in (`client/Samples.cpp`). The results are four pages that take turns: the times, how much there was to draw, the functions of the scene and of making models, and those of the interface and of the pictures that took longer than 200 milliseconds.

What is not the scene is drawn by the graphics chip, at the television's 512 x 448: `src/graphics/ChipPainter` makes what the chip reads, and `client/Screen.cpp` sends it. On a PC `src/graphics/ChipScreen` stands for the chip; `-Drt4.console=sd -Drt4.native` shows the whole game that way.

The scene goes to the chip by way of vector unit 1, as in the first test, but each picture's scene and interface are one chain for the DMA controller (`client/Chain.cpp`). There is room for two: while one is drawn, the client makes the next. `client/Live.cpp` keeps each model the way the vector unit takes it, for as long as it is on the picture, and only writes what changes: where it is, and the corners of what moves. A model that is new, or too near, costs the processor more. On a PC `client/SceneChip.cpp` and `Hardware.h` stand for the chip and the vector unit, and the test leaves `client-test.ppm` (by the chip) and `client-soft.ppm` (by the software renderer, a little later) there.

People are animated with one matrix for each bone, as in "by parts" above (`src/graphics/PartPoser`), in the SD profile of a PC too. The results show how far a made-up model comes out from the client's own way, which should be 3 at most, or nearly. Bones that the animation moves alike share a matrix. With more than 16 people in the picture those who are not near take turns: every other picture shows them in the pose they had before, in their new place (`PoseTurns`, `KeptPose`). `client/Memory.cpp` copies and fills memory 16 bytes at a time, in place of the C library's functions; its "wrong" has to be 0, too. The vertices stay as the vector unit takes them, 64 bits each, from the kept model to the chain (`Mesh::packedToShow`); "wrong" counts those that come out in another way than with plain numbers, and has to be 0. The picture of the check value is animated in the client's own way, so that the rounding of the vector unit doesn't matter there.

The loops that go over every vertex of what moves (`src/graphics/VertexLoops`) use the processor's 128-bit registers. "Vertices four at a time" compares them with plain ones, and has to say "0 wrong".

"Waiting for the chip" in the results is the time in which the processor was done and the picture before wasn't. "Pictures a second" has the steps of the game in it, of which there are always 50 a second.


The interfaces are laid out for those 512 x 448 pixels (`src/ui/NativeLayout`), so that text stays sharp: the tabs in one row, a lower chat, and nothing of importance in the 16 pixels at each of the four sides, which a television may not show. Most show a part of them, so the scene and the brown behind the tabs go on for 8 of those, and the last 8 are black (`EDGE` and `SCENE_EDGE`). The minimap is there while the right stick's button is held, or always, if the menu says so; without a controller, as in this test, it is always there.
