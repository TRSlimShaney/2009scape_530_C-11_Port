#ifndef RT4_WORLDMAPMARKERS_H
#define RT4_WORLDMAPMARKERS_H

namespace rt4 {

class Client;
class Component;

// Not in the original: "You are here" and the other marks on the world map, drawn where the map is in that frame.
//
// They are components that a script of the cache moves in each of the game's 50 steps a second, by whole tiles, and by the height of a
// box that is a little lower than the map. So they moved in jerks, and slid on the map as it was scrolled up or down.
namespace WorldMapMarkers {

// How far to move a component from where the script put it. Nothing for any other.
struct Shift { int x, y; };
Shift shiftOf(Client& client, const Component& component);

} // namespace WorldMapMarkers
} // namespace rt4

#endif
