#include "net/ServerPackets.h"

namespace rt4 {

// The server could also send 11, 23, 47, 90 and 253, which this version of the game doesn't know.
const ServerPacket* ServerPackets::find(int opcode) {
    static const std::vector<const ServerPacket*> s_byOpcode = [] {
        std::vector<const ServerPacket*> packets(256);
        for (const auto* const group : {&MapPackets::all, &PeoplePackets::all, &InterfacePackets::all, &ChatPackets::all, &GamePackets::all}) {
            for (const ServerPacket& packet : *group) packets[packet.opcode] = &packet;
        }
        return packets;
    }();
    return s_byOpcode[opcode];
}

} // namespace rt4
