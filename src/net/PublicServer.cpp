// See PublicServer.h.
#include "net/PublicServer.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "core/MonotonicClock.h"
#include "platform/Net.h"

namespace rt4 {

namespace {

const std::string DOMAIN_NAME = "2009scape.org";
const char* const SERVERS[] = {"play.2009scape.org", "test.2009scape.org"};
// Theirs in December 2026, beside what the names lead to now
const char* const KNOWN[] = {"104.167.241.85", "144.6.225.47"};
const int64_t TRY_AGAIN = 30000;  // milliseconds

enum Answer { LOOKING, UNKNOWN, PUBLIC, OTHER };

struct Lookup {
    Answer answer = LOOKING;
    int64_t since = 0;
};

// Shared with the threads that look, which may outlast it
struct Lookups {
    std::mutex lock;
    std::map<std::string, Lookup> of;
};

std::string plain(const std::string& host) {
    const char* const space = " \t\r\n";
    const size_t from = host.find_first_not_of(space);
    if (from == std::string::npos) return "";
    std::string name = host.substr(from, host.find_last_not_of(space) - from + 1);
    if (name.back() == '.') name.pop_back();
    for (char& c : name)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return name;
}

Answer lookUp(const std::string& host) {
    const std::vector<std::string> addresses = platform::network->addresses(host);
    std::vector<std::string> theirs;
    for (const char* server : SERVERS)
        for (const std::string& address : platform::network->addresses(server)) theirs.push_back(address);
    const bool isSure = !addresses.empty() && !theirs.empty();
    theirs.insert(theirs.end(), std::begin(KNOWN), std::end(KNOWN));
    for (const std::string& address : addresses)
        if (std::find(theirs.begin(), theirs.end(), address) != theirs.end()) return PUBLIC;
    return isSure ? OTHER : UNKNOWN;
}

} // namespace

bool PublicServer::isName(const std::string& host) {
    const std::string name = plain(host);
    if (name.size() < DOMAIN_NAME.size() || name.compare(name.size() - DOMAIN_NAME.size(), std::string::npos, DOMAIN_NAME) != 0) return false;
    return name.size() == DOMAIN_NAME.size() || name[name.size() - DOMAIN_NAME.size() - 1] == '.';
}

bool PublicServer::isLocal(const std::string& host) {
    const std::string name = plain(host);
    if (name == "localhost" || name == "::1") return true;
    int a, b, c, d, length = 0;
    if (std::sscanf(name.c_str(), "%3d.%3d.%3d.%3d%n", &a, &b, &c, &d, &length) != 4 || length != (int)name.size()) return false;
    // these numbers are for such networks alone
    return a == 127 || a == 10 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b <= 31) || (a == 169 && b == 254);
}

struct PublicServer::Hidden {
    std::shared_ptr<Lookups> lookups = std::make_shared<Lookups>();
    std::vector<std::string> local;  // names that were found to be: they are asked for in each frame
};

namespace {

typedef PublicServer::Hidden Hidden;

} // namespace

PublicServer::PublicServer() : hidden(new Hidden()) {}
PublicServer::~PublicServer() = default;

bool PublicServer::is(const std::string& host) {
    Hidden& my = *hidden;
    if (host.empty() || std::find(my.local.begin(), my.local.end(), host) != my.local.end()) return false;
    const std::string name = plain(host);
    if (name.empty() || isLocal(name)) {
        if (my.local.size() == 8) my.local.clear();
        my.local.push_back(host);
        return false;
    }
    if (isName(name)) return true;
    const std::shared_ptr<Lookups> lookups = my.lookups;
    const int64_t now = MonotonicClock::currentTimeMillis();
    {
        std::lock_guard<std::mutex> hold(lookups->lock);
        const auto found = lookups->of.find(name);
        if (found != lookups->of.end() && (found->second.answer != UNKNOWN || now - found->second.since < TRY_AGAIN)) return found->second.answer != OTHER;
        Lookup& lookup = lookups->of[name];
        lookup.answer = LOOKING;
        lookup.since = now;
    }
    platform::network->start([lookups, name] {
        const Answer answer = lookUp(name);
        std::lock_guard<std::mutex> hold(lookups->lock);
        lookups->of[name].answer = answer;
    });
    return true;
}

void PublicServer::forget() { Hidden& my = *hidden; my.lookups = std::make_shared<Lookups>(); }

} // namespace rt4
