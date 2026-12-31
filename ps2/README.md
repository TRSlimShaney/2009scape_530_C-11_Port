# A test program for a PlayStation 2

It draws one scene of the game, as the client saved it, by way of vector unit 1 and with a depth for each pixel, and shows how
long that takes. It is not the client: nothing moves, and only this part of a frame is measured.

1. Start the client with `-Drt4.console=sd -Drt4.depth` and type `::savescene` where there is something to see. The scene
   goes to `scene.rt4s` in the working folder, and beside it, as `scene.rt4s.ppm`, how the client drew it. It has things
   from the game's files, so it stays out of the repository, and so does a program with it inside.
2. `sh ps2/build.sh scene.rt4s build-ps2` makes `scene-test.elf`. What it needs is at the top of that file. With a compiler
   for the PC, `Pretend.cpp` first runs the vector unit's programs there and draws `pretend.ppm`, which should look the same.
3. Start `scene-test.elf` on the console, from a USB stick for example. It needs no other file. It measures for some
   seconds, with a black picture in between, and then shows the scene and its results.

What it shows, for each frame:

- Preparing: the processor puts together the chain for the vector unit (`Frame`). The corners of the models that
  move are written anew every time, as after posing them. Their colors and how their triangles are joined were prepared at
  the start, as was all of the others; the client would do that when it gets a model.
- Drawing it: from handing over the chain until the graphics chip has filled the last triangle.
- Without filling: the same, but the chip may only touch one pixel. What is left is the vector unit and the way to the chip.
- Both at once: the next frame is prepared while one is drawn. This is the frame rate that this part alone allows.
- Only what moves: the same for the figures alone, to tell what one more of them costs.
- Animating: every animation that the client applied for this scene, with the client's own code (`src/graphics/Posing`):
  the vertices are unpacked, moved and packed again. The results have to be the same as the client's; "wrong" counts those
  that aren't. It is not part of the times above. Choosing the frames and unpacking them from their file isn't in it.

If it stops with a message, the numbers in it say where.

In `vu1.vsm` a triangle takes about 33 of the unit's cycles: it turns each corner once, and then joins them.
Triangles seen from behind are sent and turned, too, and only then left out.
