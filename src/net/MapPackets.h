#ifndef RT4_MAPPACKETS_H
#define RT4_MAPPACKETS_H

namespace rt4 {

class Packet;

// The packets about the map and what happens on it
class MapPackets {
public:
    // Where the map is; "length" is the packet's. The second kind is put together from parts of others.
    static void readMap(Packet& in, int length);
    static void readMapOfParts(Packet& in, int length);

    // One change in the zone of 8x8 tiles that was named last, SceneGraph::currentChunkX and Y
    static void readZoneChange(int opcode, Packet& in);
};

} // namespace rt4

#endif
