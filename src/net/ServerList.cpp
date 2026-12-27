// See ServerList.h.
#include "net/ServerList.h"

#include "client/Client.h"
#include "config/GlobalConfig.h"
#include "config/GlobalJsonConfig.h"
#include "core/Object.h"
#include "core/Owned.h"
#include "core/PortFile.h"
#include "net/PublicServer.h"

namespace rt4 {

constexpr int ServerList::DEFAULT;

namespace {

const int FIRST_PORT = 43594;  // a server's port is this and its world

std::string trimmed(const std::string& s) {
    const char* const space = " \t\r\n";
    const size_t from = s.find_first_not_of(space);
    return from == std::string::npos ? std::string() : s.substr(from, s.find_last_not_of(space) - from + 1);
}

} // namespace

struct ServerList::Hidden {
    std::vector<ServerList::Server> servers;
    int chosen = ServerList::DEFAULT;
    ServerList::Server standard, running;
};

namespace {

typedef ServerList::Hidden Hidden;

const ServerList::Server& current(Hidden& my) { return my.chosen == ServerList::DEFAULT ? my.standard : my.servers[(size_t)my.chosen]; }

const char* const FILE_NAME = "servers.txt";

void save(Hidden& my) { PortFile::write(FILE_NAME, ServerList::format(my.servers, my.chosen)); }

void load(Hidden& my) {
    my.servers.clear();
    my.chosen = ServerList::DEFAULT;
    ServerList::parseFile(PortFile::read(FILE_NAME), my.servers, my.chosen);
}

} // namespace

ServerList::ServerList() : hidden(new Hidden()) {}
ServerList::~ServerList() = default;

void ServerList::apply() {
    Hidden& my = *hidden;
    const Borrowed<GlobalJsonConfig> config = theClient().jsonConfig;
    my.standard.name = "Default";
    my.standard.address = config != nullptr ? config->ip_management : GlobalConfig::DEFAULT_HOSTNAME;
    my.standard.port = (config != nullptr ? config->server_port : GlobalConfig::DEFAULT_PORT) + theClient().worldListId;
    load(my);
    my.running = current(my);
    if (my.chosen == DEFAULT) return;
    const Server& server = my.servers[(size_t)my.chosen];
    if (theClient().jsonConfig == nullptr) theClient().jsonConfig = makeOwned<GlobalJsonConfig>();
    GlobalJsonConfig& c = *theClient().jsonConfig;
    const int world = server.port - FIRST_PORT;
    c.ip_management = c.ip_address = server.address;
    c.world = world >= 1 && world <= 255 ? world : 1;
    c.server_port = server.port - c.world;  // the client adds the world to it
    c.wl_port = server.port;
    theClient().worldListId = c.world;
}

const std::vector<ServerList::Server>& ServerList::servers() { Hidden& my = *hidden; return my.servers; }

const ServerList::Server& ServerList::defaultServer() { Hidden& my = *hidden; return my.standard; }

int ServerList::chosen() { Hidden& my = *hidden; return my.chosen; }

void ServerList::choose(int index) {
    Hidden& my = *hidden;
    my.chosen = index;
    save(my);
}

void ServerList::put(int index, const Server& server) {
    Hidden& my = *hidden;
    if (index == DEFAULT) my.servers.push_back(server);
    else my.servers[(size_t)index] = server;
    save(my);
}

void ServerList::remove(int index) {
    Hidden& my = *hidden;
    my.servers.erase(my.servers.begin() + index);
    if (my.chosen == index) my.chosen = DEFAULT;
    else if (my.chosen > index) my.chosen--;
    save(my);
}

bool ServerList::restartNeeded() { Hidden& my = *hidden; return current(my).toString() != my.running.toString(); }

bool ServerList::isPublic() {
    if (theClient().publicServer.is(theClient().gameServer.host) || theClient().publicServer.is(theClient().worldListServer.host)) return true;
    const Borrowed<GlobalJsonConfig> config = theClient().jsonConfig;
    return config != nullptr && (theClient().publicServer.is(config->ip_management) || theClient().publicServer.is(config->ip_address));
}

bool ServerList::parse(const std::string& name, const std::string& address, const std::string& port, Server& server) {
    std::string host = trimmed(address), number = trimmed(port);
    const size_t colon = host.find(':');
    if (colon != std::string::npos) {
        number = host.substr(colon + 1);
        host.resize(colon);
    }
    if (host.empty() || host.size() > 253 || number.empty() || number.size() > 5) return false;
    for (char c : host)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_')) return false;
    int value = 0;
    for (char c : number) {
        if (c < '0' || c > '9') return false;
        value = value * 10 + (c - '0');
    }
    if (value < 2 || value > 65535) return false;
    server.name = trimmed(name);
    if (server.name.empty()) server.name = host;
    server.address = host;
    server.port = value;
    return true;
}

std::string ServerList::format(const std::vector<Server>& servers, int chosen) {
    std::string r = "# The servers in the F10 menu: address:port name. A * before one makes it the one in use;\n"
                    "# without any it is config.json's. The port is 43594 and the server's world: 43595 for world 1.\n";
    for (size_t i = 0; i < servers.size(); i++)
        r += ((int)i == chosen ? "*" : "") + servers[i].toString() + " " + servers[i].name + "\n";
    return r;
}

void ServerList::parseFile(const std::string& text, std::vector<Server>& servers, int& chosen) {
    servers.clear();
    chosen = DEFAULT;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = trimmed(text.substr(at, end - at));
        at = end + 1;
        if (line.empty() || line[0] == '#') continue;
        const bool used = line[0] == '*';
        if (used) line = trimmed(line.substr(1));
        const size_t space = line.find_first_of(" \t");
        Server server;
        if (!parse(space == std::string::npos ? "" : line.substr(space), line.substr(0, space), std::to_string(FIRST_PORT + 1), server)) continue;
        if (used) chosen = (int)servers.size();
        servers.push_back(server);
    }
}

} // namespace rt4
