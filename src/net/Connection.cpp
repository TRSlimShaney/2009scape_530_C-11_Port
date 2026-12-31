#include "net/Connection.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <utility>
#include <vector>

#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"
#include "platform/Net.h"
#include "client/Client.h"

namespace rt4 {

namespace {

const size_t MAX_UNSENT = 4900;


} // namespace

struct Connection::Line {
    std::unique_ptr<platform::Socket> socket;
    std::atomic<int> state{OPENING};
    std::atomic<bool> hasFailed{false};  // to send

    std::mutex lock;  // for these:
    std::condition_variable changed;
    std::vector<int8_t> unsent;
    bool isClosed = false;
};

Connection::Connection() : line_(std::make_shared<Line>()) {}

Connection::Connection(std::unique_ptr<platform::Socket> socket) : Connection() {
    line_->socket = std::move(socket);
    line_->state = OPEN;
}

Connection::~Connection() { close(); }

Owned<Connection> Connection::open(Client& client, const std::string& host, int port) {
    Owned<Connection> connection(new Connection());
    const std::shared_ptr<Line> line = connection->line_;
    platform::network->start([line, host, port, &client] {
        try {
            if (client.connectionsRefusedUntil > MonotonicClock::currentTimeMillis()) throw IoError("refused for a test");
            line->socket = platform::network->connect(host, port);
            line->state = OPEN;
        } catch (const std::exception&) {
            line->state = FAILED;
        }
    });
    return connection;
}

Connection::State Connection::state() const { return (State)line_->state.load(); }

int Connection::available() {
    if (isClosed_ || isBroken_ || state() != OPEN) return 0;
    if (OneThread::isOn()) sendWaiting();
    return line_->socket->available();
}

int Connection::read() {
    if (isClosed_) return 0;
    if (isBroken_) throw IoError("broken off");
    int8_t byte = 0;
    return line_->socket->receive(&byte, 1) <= 0 ? -1 : byte & 0xFF;
}

void Connection::read(int8_t* to, int length) {
    if (isClosed_) return;
    if (isBroken_) throw IoError("broken off");
    while (length > 0) {
        const int count = line_->socket->receive(to, length);
        if (count <= 0) throw EndOfFile();
        to += count;
        length -= count;
    }
}

void Connection::write(const int8_t* from, int length) {
    if (isClosed_) return;
    check();
    if (line_->socket->sendsAtOnce()) {
        line_->socket->send(from, length);
        return;
    }
    if (isBroken_) {
        line_->hasFailed = true;
        return;
    }
    if (OneThread::isOn()) {
        line_->unsent.insert(line_->unsent.end(), from, from + length);
        sendWaiting();
        if (line_->unsent.size() >= MAX_UNSENT) throw IoError("the server takes nothing");
        return;
    }
    std::lock_guard<std::mutex> lock(line_->lock);
    line_->unsent.insert(line_->unsent.end(), from, from + length);
    if (line_->unsent.size() >= MAX_UNSENT) throw IoError("the server takes nothing");
    if (!sender_.joinable()) sender_ = std::thread(sendAll, line_);
    line_->changed.notify_all();
}

// With OneThread, as much as goes without waiting
void Connection::sendWaiting() {
    std::vector<int8_t>& unsent = line_->unsent;
    if (unsent.empty()) return;
    try {
        unsent.erase(unsent.begin(), unsent.begin() + line_->socket->sendSome(unsent.data(), (int)unsent.size()));
    } catch (const IoError&) {
        line_->hasFailed = true;
        unsent.clear();
    }
}

void Connection::check() {
    if (!isClosed_ && OneThread::isOn()) sendWaiting();
    if (!isClosed_ && line_->hasFailed.exchange(false)) throw IoError("not sent");
}

void Connection::sendAll(const std::shared_ptr<Line>& line) {
    std::unique_lock<std::mutex> lock(line->lock);
    while (true) {
        line->changed.wait(lock, [&] { return !line->unsent.empty() || line->isClosed; });
        if (line->unsent.empty()) return;
        const std::vector<int8_t> bytes = line->unsent;
        lock.unlock();
        try {
            line->socket->send(bytes.data(), (int)bytes.size());
        } catch (const IoError&) {
            line->hasFailed = true;
        }
        lock.lock();
        line->unsent.erase(line->unsent.begin(), line->unsent.begin() + bytes.size());
    }
}

void Connection::close() {
    if (isClosed_) return;
    isClosed_ = true;
    {
        std::lock_guard<std::mutex> lock(line_->lock);
        line_->isClosed = true;
        line_->changed.notify_all();
    }
    if (sender_.joinable()) sender_.join();
    if (OneThread::isOn()) sendWaiting();  // what doesn't go now is lost: the game doesn't wait for a server that takes nothing
    if (state() == OPEN) line_->socket.reset();
}

void Connection::breakOff() { isBroken_ = true; }
void Connection::refuseNew(Client& client) { client.connectionsRefusedUntil = MonotonicClock::currentTimeMillis() + 5000; }

} // namespace rt4
