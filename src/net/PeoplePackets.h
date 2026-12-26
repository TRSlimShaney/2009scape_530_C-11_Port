#ifndef RT4_PEOPLEPACKETS_H
#define RT4_PEOPLEPACKETS_H

namespace rt4 {

class Packet;

// The packets that tell where the players and NPCs around are, and what they do. "length" is the packet's.
class PeoplePackets {
public:
    static void readPlayers(Packet& in, int length);
    static void readNpcs(Packet& in, int length);
};

} // namespace rt4

#endif
