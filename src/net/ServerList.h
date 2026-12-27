// Not in the original: the servers the port's menu offers. The default is the one the original client would use, from
// config.json or built in; the others are the player's own, kept in servers.txt beside the preferences.
//
// Everything the client loads comes from its server as it starts, so a choice counts from the next start.
#ifndef RT4_SERVERLIST_H
#define RT4_SERVERLIST_H

#include <memory>
#include <string>
#include <vector>

namespace rt4 {

class Client;

class ServerList {
    Client& client_;

public:
    explicit ServerList(Client& client);
    ~ServerList();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only ServerList.cpp knows

    struct Server {
        std::string name, address;
        int port;  // the one it listens on: 43594 + its world, as servers for this client have it
        std::string toString() const { return address + ":" + std::to_string(port); }
    };
    static constexpr int DEFAULT = -1;

    // As the client starts, before it uses config.json's server: reads the file and puts the chosen
    // server in its place.
    void apply();

    const std::vector<Server>& servers();
    const Server& defaultServer();
    // The chosen one: DEFAULT or a place in servers().
    int chosen();
    void choose(int index);
    // Puts a server at index, or at the end for DEFAULT.
    void put(int index, const Server& server);
    void remove(int index);
    // Whether the chosen server isn't the one this run of the client uses.
    bool restartNeeded();

    // Whether the client is on 2009scape's own public servers, where the port does nothing by itself for the
    // player (PadSettings::opensDoors, queuesActions) and takes no input from a file. Also on a world of theirs that
    // has another address, and by the number of theirs (PublicServer).
    bool isPublic();

    // Fills in a server from what was typed: an address may have its port with it ("host:43595").
    // False if it can't be one.
    static bool parse(const std::string& name, const std::string& address, const std::string& port, Server& server);
    // The file's text.
    static std::string format(const std::vector<Server>& servers, int chosen);
    static void parseFile(const std::string& text, std::vector<Server>& servers, int& chosen);
};

} // namespace rt4

#endif
