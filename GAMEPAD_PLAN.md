# Native gamepad support

**Goal:** play from login to logout on a gamepad without a mouse-style cursor. The left stick either walks your character or moves a marker over the ground (two modes, below), a button acts on the target, and interfaces are moved through by focus. Mouse and keyboard keep working, and the client switches to whichever was used last.

## Controls (first proposal, Xbox names)
- **Left stick:** walk, or move the marker, relative to the camera. Click it to switch modes. **Right stick:** turn and tilt the camera; click it to face north.
- **A:** do the target's main action (Talk-to, Chop down, Attack). **X:** list all its actions. **B:** back, close or cancel.
- **LB / RB:** previous or next target. **Y:** inventory. **View:** world map. **Menu:** the F10 port settings.
- **Hold LT:** a wheel of the side tabs (stats, prayer, magic and so on). **RT:** switch run on or off.
- **D-pad:** four shortcuts you assign: an item, a spell or a prayer.

## The two left stick modes
- **Direct (the default):** the stick walks your character, and targets are picked from what is near and in front of you.
- **Sky cursor:** after The Sims on consoles, in concept only, with a marker of our own design. The stick glides a marker over the ground in the 3D world, and the camera follows the marker instead of your character.
  - It moves faster the further you push, slows and settles gently on things you can use, and follows slopes.
  - **A** on open ground walks there; on a target it does the main action. **X** lists all its actions. Your character walks over by itself while you look elsewhere.
  - **B** brings the marker and camera back to your character. They also return if you teleport or change area.
  - It stays within about 15 tiles of you, since the server doesn't send characters or items further away. On screen, an arrow points back when your character is out of view.
- Both use the same targets, actions, prompts and interface focus, so the second mode adds a marker and a camera, not a second system. The mode is saved.

## Action queue (sky cursor mode)
After The Sims, again in concept only: line up several things and your character does them in turn while you look ahead with the marker. Only in sky cursor mode: in direct mode you are steering your character, so A always acts at once.
- **Adding:** if your character is idle, A acts at once. While they are busy, a tap of A adds to the queue, and holding A does it now instead. Anything in X's list can be queued the same way, and so can walking to a spot.
- **Seeing it:** a short list of entries at the top left shows the current action and what follows, with names from the game's own list. Queued targets keep a faint, numbered outline in the world. Up to 8 entries.
- **Taking back:** a tap of B still brings the marker back. Hold B to remove the last entry; keep holding to clear them all. Doing something "now", or switching to direct mode, also clears the queue.
- **When one is finished:** the server doesn't say, so the client judges by what it sees: your character has stopped walking and animating, and in a fight facing the enemy, for about two server steps (1.2 s), or the target is gone. So a fight lasts until the enemy is dead, and chopping until the tree falls or you stop.
- **Before each one starts:** the target is looked up again and its list built anew. If it is gone or no longer has that action, the entry is skipped, with a short note.
- **Pausing:** the queue waits while a dialogue, bank, shop or other window is open. It is cleared on death, teleport, a change of area or logout.
- The queue lives in the client: the server gets one ordinary action at a time, never ahead of time. World actions only: items and spells (eat, use on, cast on) always act at once.

## How each part works
- **Walking:** aim a few tiles ahead, use the client's own pathfinder, and send ordinary walk clicks. Resend only when the direction changes or the path runs short. The server moves you a tile at a time (0.6 s a step), so it will steer like clicks do, not like a free-roaming game.
- **Doors (direct mode):** walking into a closed door or gate opens it, and you keep walking through. Once for each push of the stick, so a locked one isn't tried over and over. Passing along a wall opens nothing.
- **Targets:** score nearby NPCs, objects, ground items and players by distance and by where you face, or by distance from the marker in sky cursor mode. Mark the best one and show its name and action. Actions come from the game's own right-click list, so they match the mouse.
- **Interfaces:** collect the visible buttons and slots, and move focus to the nearest one in the direction pressed. Focus counts as the hover place, unseen, so the game's highlights and tooltips still work. Dialogue options and "continue" get focus by themselves.
- **Items:** A uses the main option, X lists the rest. "Use" and spells stay armed while you pick a target in the world or inventory. Dragging is done without a cursor: pick up, move focus, put down; sliders and scroll bars move with the stick.
- **Typing:** an on-screen keyboard for login, chat, bank search and amounts.
- **Prompts:** button hints along the bottom, with Xbox labels only for now, following the HUD scale.
- **Settings:** a Gamepad page in F10 for button mapping, dead zones, camera speed, inverted tilt and vibration, saved on their own.

## Steps, each tested and offered for commit separately
1. *(Done)* Controller input through SDL2 (already used), hot-plugging, camera and F10 menu, plus scripted controller input for tests.
2. *(Done)* Walking and running with the stick, opening doors on the way.
3. *(Done)* Targets, main action, action list and prompts. *The game is playable outdoors from here.*
4. *(Done)* Sky cursor mode: marker, following camera, settling on targets, return to character.
5. *(Done)* Action queue for sky cursor mode: adding, showing, taking back, and going on when one is finished.
6. *(Done)* Focus in interfaces: dialogue, inventory, tabs, bank, shops, login.
7. *(Done)* On-screen keyboard, tab wheel, shortcuts, world map.
8. *(Done)* Settings page, with the queue on or off, remapping, documentation, a full play-through on the server copy.

## Risks
- Interfaces are the largest part: they were made for a mouse, and some (puzzles, sliders, drag-only ones) may need their own handling. Each gets its own focus or stick control. There is no cursor fallback; if one can't be done without it, I'll bring that interface to you first.
- Everything sent stays within what mouse clicks can send, one action per press, and nothing repeats by itself. Some servers may still have their own rules on input.
- The queue sends a press's action later, perhaps while you aren't touching the pad. That is closer to automation than the rest, and some servers may not allow it, so it can be switched off. So can opening doors.
- On 2009scape's public servers (`2009scape.org` and everything under it, also by number: `ServerList::isPublic`) both are always off, whatever is set, and the test options that play input from a file do nothing. Anything new that acts without a press of its own must ask the same (`PadSettings::opensDoors`, `queuesActions`).
- Judging when an action is finished is a guess for some of them (pauses between swings, slow crafting). Too early would cut an action short, so it will lean towards waiting, and needs trying on the server copy.
- I can simulate a controller, but the feel (dead zones, target choice) needs you with your 8BitDo Ultimate 2C after steps 2 to 5. It is an XInput pad, so it should work through SDL2 without a special mapping. Its extra L4 / R4 buttons may not show up as buttons of their own, so nothing will depend on them.
- The camera normally stays on your character. Following the marker needs care with roofs, scenes where the server takes over the camera, and the edge of the loaded map.

## Decided
- Direct mode is the default, prompts are Xbox only for now, and no cursor.

## Question for you
- Should LB / RB cycle only enemies during a fight, or everything nearby? I suggest everything, with enemies first during a fight, and will do that unless you say otherwise.

*Still open from before: the frame time and full screen checks. I suggest doing them before step 1.*
