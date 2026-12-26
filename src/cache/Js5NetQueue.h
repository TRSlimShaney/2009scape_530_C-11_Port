#ifndef RT4_JS5NETQUEUE_H
#define RT4_JS5NETQUEUE_H

#include <atomic>
#include <cstdint>
#include <deque>

#include "core/Object.h"
#include "core/Owned.h"


namespace rt4 {

class Buffer;
class Connection;
class Js5NetRequest;

// Asks the file server for groups, over one connection that it is handed and gives up when it fails.
class Js5NetQueue {
public:
    static const int BAD_DATA = -1;       // what response says after rekey()
    static const int NO_CONNECTION = -2;  // and after a failure of the connection

    Js5NetQueue();
    ~Js5NetQueue();

    // Goes over to that connection: what hasn't come is asked for again on it.
    void start(bool loggedIn, Owned<Connection> connection);
    // Sends what is asked for and takes what has come. False if something waits for a connection.
    bool loop();
    void quit();

    // Room behind the answer is left for a trailer of that length. Refuses more than 20 of a kind.
    Ref<Js5NetRequest> read(int archive, int trailerLength, int group, bool urgent);
    int getUrgentRequestCount() const { return urgent_.count(); }
    int getPrefetchRequestCount() const { return prefetch_.count(); }
    bool isUrgentRequestQueueFull() const { return getUrgentRequestCount() >= MAX_REQUESTS; }
    bool isPrefetchRequestQueueFull() const { return getPrefetchRequestCount() >= MAX_REQUESTS; }

    void writeLoggedIn(bool loggedIn);
    void drop();   // tells the server to forget what was asked for
    void rekey();  // the answers are damaged: on the next connection they come scrambled with a key
    void breakConnection();

    bool isConnected() const { return connection_ != nullptr; }
    int encryptionKey() const { return encryptionKey_; }

    std::atomic<int> errors{0};  // since the last sound answer
    std::atomic<int> response{0};

private:
    static const int MAX_REQUESTS = 20;
    static const int BLOCK = 512;

    struct Requests {
        std::deque<Ref<Js5NetRequest>> pending;   // not asked for on this connection
        std::deque<Ref<Js5NetRequest>> inFlight;  // asked for
        int count() const { return (int)(pending.size() + inFlight.size()); }
    };

    enum Message { PREFETCH = 0, URGENT = 1, LOGGED_IN = 2, LOGGED_OUT = 3, KEY = 4, GREETING = 6, DROP = 7 };

    bool isIdle() const { return urgent_.count() == 0 && prefetch_.count() == 0; }
    void write(Message message, int value);  // throws if the connection fails
    void send(Message message, int value);   // gives the connection up instead
    void sendPending(Requests& requests, Message message);
    void read(int8_t* to, int length);
    void readHeader(int available);
    void readBody(int available);
    void close();
    void fail();

    Owned<Connection> connection_;
    Requests urgent_, prefetch_;
    Ref<Js5NetRequest> current_;  // whose answer is coming
    Owned<Buffer> header_;          // what has come of the next header or block mark
    int encryptionKey_ = 0;
    int silence_ = 0;             // milliseconds since something came
    int64_t previousLoop_ = 0;
};

} // namespace rt4

#endif
