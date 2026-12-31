#ifndef RT4_CONNECTION_H
#define RT4_CONNECTION_H

#include <cstdint>
#include <memory>
#include <string>
#include <thread>

#include "core/Object.h"
#include "core/Owned.h"

namespace platform {
class Socket;
}

namespace rt4 {

class Client;

// A connection to a server. It opens and sends on other threads, so the game goes on meanwhile; only
// reading more than is available waits. A failure throws IoError. With OneThread the game waits while it opens, and what
// can't be sent at once goes with the next call of write, check or available.
class Connection {
public:
    enum State { OPENING, OPEN, FAILED };

    static Owned<Connection> open(Client& client, const std::string& host, int port);
    explicit Connection(std::unique_ptr<platform::Socket> socket);
    ~Connection();

    State state() const;
    int available();
    int read();  // a byte, or -1 at the end
    void read(int8_t* to, int length);
    void write(const int8_t* from, int length);  // a failure to send them shows the next time, or in check()
    void check();
    void close();  // when everything is sent

    // For trying out what happens then: the other end is silent, and new connections fail for 5 seconds.
    void breakOff();
    static void refuseNew(Client& client);

private:
    struct Line;
    Connection();
    void sendWaiting();
    static void sendAll(const std::shared_ptr<Line>& line);

    std::shared_ptr<Line> line_;  // also held by the other threads
    std::thread sender_;
    bool isClosed_ = false, isBroken_ = false;
};

} // namespace rt4

#endif
