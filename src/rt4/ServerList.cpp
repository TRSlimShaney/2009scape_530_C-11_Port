// See ServerList.h.
#include "rt4/ServerList.h"

#include "rt4/GlobalConfig.h"
#include "rt4/GlobalJsonConfig.h"
#include "rt4/SignLink.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

constexpr jint ServerList::DEFAULT;

namespace {

const jint FIRST_PORT = 43594;  // a server's port is this and its world

std::vector<ServerList::Server> s_servers;
jint s_chosen = ServerList::DEFAULT;
ServerList::Server s_default, s_running;

std::string trimmed(const std::string& s) {
    const char* const space = " \t\r\n";
    const size_t from = s.find_first_not_of(space);
    return from == std::string::npos ? std::string() : s.substr(from, s.find_last_not_of(space) - from + 1);
}

const ServerList::Server& current() { return s_chosen == ServerList::DEFAULT ? s_default : s_servers[(size_t)s_chosen]; }

jvm::String path() { return SignLink::homeDir + "servers.txt"; }

void save() {
    const std::string text = ServerList::format(s_servers, s_chosen);
    jvm::JArray<jbyte> bytes((jint)text.size());
    for (jint i = 0; i < bytes.length(); i++) bytes[i] = (jbyte)text[(size_t)i];
    try {
        // beside it first: what is there stays if this fails
        jvm::File file(path()), beside(path() + ".tmp");
        beside.delete_();
        {
            jvm::RandomAccessFile out(jvm::jnew<jvm::File>(beside.getPath()), "rw");
            out.write(bytes, 0, bytes.length());
            out.close();
        }
        file.delete_();
        beside.renameTo(file);
    } catch (const jvm::Exception&) {
        jvm::eprintln("Can't write " + path());
    }
}

void load() {
    s_servers.clear();
    s_chosen = ServerList::DEFAULT;
    if (!jvm::File(path()).exists()) return;
    try {
        jvm::RandomAccessFile in(jvm::jnew<jvm::File>(path()), "r");
        jvm::JArray<jbyte> bytes((jint)in.length());
        jint read = 0;
        while (read < bytes.length()) {
            const jint n = in.read(bytes, read, bytes.length() - read);
            if (n <= 0) break;
            read += n;
        }
        in.close();
        std::string text;
        for (jint i = 0; i < read; i++) text += (char)bytes[i];
        ServerList::parseFile(text, s_servers, s_chosen);
    } catch (const jvm::Exception&) {
        jvm::eprintln("Can't read " + path());
    }
}

} // namespace

void ServerList::apply() {
    const jvm::Ref<GlobalJsonConfig> config = GlobalJsonConfig::instance;
    s_default.name = "Default";
    s_default.address = config != nullptr ? config->ip_management : GlobalConfig::DEFAULT_HOSTNAME;
    s_default.port = (config != nullptr ? config->server_port : GlobalConfig::DEFAULT_PORT) + client::worldListId;
    load();
    s_running = current();
    if (s_chosen == DEFAULT) return;
    const Server& server = s_servers[(size_t)s_chosen];
    if (GlobalJsonConfig::instance == nullptr) GlobalJsonConfig::instance = jvm::jnew<GlobalJsonConfig>();
    GlobalJsonConfig& c = *GlobalJsonConfig::instance;
    const jint world = server.port - FIRST_PORT;
    c.ip_management = c.ip_address = server.address;
    c.world = world >= 1 && world <= 255 ? world : 1;
    c.server_port = server.port - c.world;  // the client adds the world to it
    c.wl_port = c.js5_port = server.port;
    client::worldListId = c.world;
}

const std::vector<ServerList::Server>& ServerList::servers() { return s_servers; }

const ServerList::Server& ServerList::defaultServer() { return s_default; }

jint ServerList::chosen() { return s_chosen; }

void ServerList::choose(jint index) {
    s_chosen = index;
    save();
}

void ServerList::put(jint index, const Server& server) {
    if (index == DEFAULT) s_servers.push_back(server);
    else s_servers[(size_t)index] = server;
    save();
}

void ServerList::remove(jint index) {
    s_servers.erase(s_servers.begin() + index);
    if (s_chosen == index) s_chosen = DEFAULT;
    else if (s_chosen > index) s_chosen--;
    save();
}

jboolean ServerList::restartNeeded() { return current().toString() != s_running.toString(); }

jboolean ServerList::parse(const std::string& name, const std::string& address, const std::string& port, Server& server) {
    std::string host = trimmed(address), number = trimmed(port);
    const size_t colon = host.find(':');
    if (colon != std::string::npos) {
        number = host.substr(colon + 1);
        host.resize(colon);
    }
    if (host.empty() || host.size() > 253 || number.empty() || number.size() > 5) return false;
    for (char c : host)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_')) return false;
    jint value = 0;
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

std::string ServerList::format(const std::vector<Server>& servers, jint chosen) {
    std::string r = "# The servers in the F10 menu: address:port name. A * before one makes it the one in use;\n"
                    "# without any it is config.json's. The port is 43594 and the server's world: 43595 for world 1.\n";
    for (size_t i = 0; i < servers.size(); i++)
        r += ((jint)i == chosen ? "*" : "") + servers[i].toString() + " " + servers[i].name + "\n";
    return r;
}

void ServerList::parseFile(const std::string& text, std::vector<Server>& servers, jint& chosen) {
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
        if (used) chosen = (jint)servers.size();
        servers.push_back(server);
    }
}

} // namespace rt4
