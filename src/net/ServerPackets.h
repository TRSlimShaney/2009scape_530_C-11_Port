#ifndef RT4_SERVERPACKETS_H
#define RT4_SERVERPACKETS_H

#include <cstdint>
#include <vector>

namespace rt4 {

class Client;
class Packet;

// A kind of packet that the server sends
struct ServerPacket {
    enum { BYTE = -1, SHORT = -2 };  // the length is in front of it, in one or two bytes

    int opcode;
    int length;
    void (*read)(Client& client, Packet& in, int length);
};

class ServerPackets {
public:
    static const ServerPacket* find(int opcode);  // null if there is no such packet
};

// Where they are read
struct MapPackets {
    static const std::vector<ServerPacket> all;
    static void readMap(Client& client, Packet& in, int length);  // comes with the login, too
};
struct PeoplePackets {
    static const std::vector<ServerPacket> all;
};
struct InterfacePackets {
    static const std::vector<ServerPacket> all;
};
struct ChatPackets {
    static const std::vector<ServerPacket> all;
};
struct GamePackets {
    static const std::vector<ServerPacket> all;
};

// 65535 stands for no id.
inline int idOrNone(int id) { return id == 65535 ? -1 : id; }

} // namespace rt4

#endif
