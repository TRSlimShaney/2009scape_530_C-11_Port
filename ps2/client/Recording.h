// What a server sent to a client that played, written down there (Recorder) and given to the client of the test later
// (Player), which needs no server and no network then.
#ifndef RT4_PS2_CLIENT_RECORDING_H
#define RT4_PS2_CLIENT_RECORDING_H

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "platform/Net.h"

namespace recording {

// Both have the client make up the same "random" key when it logs in, or what follows couldn't be read again.
const int64_t SEED = 530;

class Recorder : public platform::Network {
public:
    Recorder(platform::Network& real, const std::string& path);
    ~Recorder();
    void start(const std::function<void()>& job) override { real_.start(job); }
    std::unique_ptr<platform::Socket> connect(const std::string& host, int port) override;
    std::string hostName(int address) override { return real_.hostName(address); }
    std::vector<std::string> addresses(const std::string& host) override { return real_.addresses(host); }
    void openBrowser(const std::string& url) override { real_.openBrowser(url); }

private:
    platform::Network& real_;
    std::FILE* const file_;
    int connections_ = 0;
};

class Player : public platform::Network {
public:
    explicit Player(std::vector<uint8_t> file);
    void start(const std::function<void()>& job) override { job(); }
    std::unique_ptr<platform::Socket> connect(const std::string& host, int port) override;
    std::string hostName(int) override { return "server"; }
    std::vector<std::string> addresses(const std::string&) override { return std::vector<std::string>(); }
    void openBrowser(const std::string&) override {}

    int64_t gameTime() const;     // milliseconds since the game's connection was opened, or -1
    int64_t gameLength() const;   // until its last bytes
    struct Bytes {                // that came at once
        int64_t time;             // milliseconds after the connection was opened
        int sent;                 // how much the client had sent by then
        size_t at, length;        // in file
    };
    struct Line {
        int first = -1;           // the first byte that the client sent: what the connection is for
        bool isUsed = false;
        std::vector<Bytes> all;
    };
    std::vector<uint8_t> file;
    std::vector<Line> lines;
    int64_t gameStart = -1;       // by the layer's clock, in nanoseconds
};

} // namespace recording

#endif
