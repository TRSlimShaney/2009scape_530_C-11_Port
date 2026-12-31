#include "Recording.h"

#include <algorithm>
#include <cstring>

#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "core/Random.h"

#ifndef RT4_RECORDER_ONLY
#include "Layer.h"
#endif

namespace recording {

namespace {

const int GAME = 14;  // the first byte of a connection to play

struct Record {  // and then the bytes
    uint8_t line, first, unused[2];
    uint32_t time, sent, length;
};

class Recorded : public platform::Socket {
public:
    Recorded(std::unique_ptr<platform::Socket> real, std::FILE* file, int line) : real_(std::move(real)), file_(file), line_(line), start_(rt4::MonotonicClock::nanoseconds()) {}
    int available() override { return real_->available(); }
    int receive(int8_t* to, int length) override {
        const int got = real_->receive(to, length);
        if (got > 0) {
            const Record record = {(uint8_t)line_, (uint8_t)first_, {0, 0}, (uint32_t)((rt4::MonotonicClock::nanoseconds() - start_) / 1000000), (uint32_t)sent_, (uint32_t)got};
            std::fwrite(&record, sizeof record, 1, file_);
            std::fwrite(to, 1, (size_t)got, file_);
            std::fflush(file_);
        }
        if (length == 8 && first_ == GAME) rt4::seedRandomDouble(SEED);  // the server's half of the key: the client's comes next
        return got;
    }
    void send(const int8_t* from, int length) override {
        note(from, length);
        real_->send(from, length);
    }
    int sendSome(const int8_t* from, int length) override {
        const int count = real_->sendSome(from, length);
        note(from, count);
        return count;
    }
    bool sendsAtOnce() const override { return real_->sendsAtOnce(); }

private:
    void note(const int8_t* from, int length) {
        if (first_ < 0 && length > 0) first_ = (uint8_t)from[0];
        sent_ += length;
    }
    const std::unique_ptr<platform::Socket> real_;
    std::FILE* const file_;
    const int line_;
    const int64_t start_;
    int first_ = -1, sent_ = 0;
};

} // namespace

Recorder::Recorder(platform::Network& real, const std::string& path) : real_(real), file_(std::fopen(path.c_str(), "wb")) {}
Recorder::~Recorder() { std::fclose(file_); }
std::unique_ptr<platform::Socket> Recorder::connect(const std::string& host, int port) {
    return std::unique_ptr<platform::Socket>(new Recorded(real_.connect(host, port), file_, connections_++));
}

#ifndef RT4_RECORDER_ONLY

namespace {

class Played : public platform::Socket {
public:
    explicit Played(Player& player) : player_(player), start_(layer::now) {}
    int available() override {
        if (line_ == nullptr) return 0;
        size_t count = 0;
        for (size_t i = next_; i < line_->all.size() && hasCome(i); i++) count += line_->all[i].length;
        return (int)count - (int)taken_;
    }
    int receive(int8_t* to, int length) override {
        if (line_ == nullptr || next_ >= line_->all.size()) return 0;
        const Player::Bytes& from = line_->all[next_];
        layer::now = std::max(layer::now, start_ + from.time * 1000000);  // waits for it
        const int count = (int)std::min((size_t)length, from.length - taken_);
        std::memcpy(to, &player_.file[from.at + taken_], (size_t)count);
        taken_ += (size_t)count;
        if (taken_ == from.length) {
            taken_ = 0;
            next_++;
        }
        if (length == 8 && line_->first == GAME) rt4::seedRandomDouble(SEED);
        return count;
    }
    void send(const int8_t* from, int length) override {
        if (line_ == nullptr && length > 0) {
            for (Player::Line& line : player_.lines) {
                if (line.isUsed || line.first != (uint8_t)from[0]) continue;
                line_ = &line;
                line.isUsed = true;
                if (line.first == GAME) player_.gameStart = start_;
                break;
            }
            if (line_ == nullptr) std::printf("nothing was recorded for a connection that begins with %d\n", (uint8_t)from[0]);
        }
        sent_ += length;
    }
    bool sendsAtOnce() const override { return true; }

private:
    bool hasCome(size_t i) const {
        const Player::Bytes& bytes = line_->all[i];
        if (layer::now < start_ + bytes.time * 1000000) return false;
        return (line_->first == GAME && i >= 4) || sent_ >= bytes.sent;  // answers come after what they answer
    }
    Player& player_;
    const int64_t start_;
    Player::Line* line_ = nullptr;
    size_t next_ = 0, taken_ = 0;
    int sent_ = 0;
};

} // namespace

Player::Player(std::vector<uint8_t> all) : file(std::move(all)) {
    for (size_t at = 0; at + sizeof(Record) <= file.size();) {
        Record record;
        std::memcpy(&record, &file[at], sizeof record);
        at += sizeof record;
        if (lines.size() <= record.line) lines.resize(record.line + 1u);
        lines[record.line].first = record.first;
        lines[record.line].all.push_back({record.time, (int)record.sent, at, record.length});
        at += record.length;
    }
}

std::unique_ptr<platform::Socket> Player::connect(const std::string&, int) { return std::unique_ptr<platform::Socket>(new Played(*this)); }
int64_t Player::gameTime() const { return gameStart < 0 ? -1 : (layer::now - gameStart) / 1000000; }
int64_t Player::gameLength() const {
    for (const Line& line : lines) if (line.first == GAME && !line.all.empty()) return line.all.back().time;
    return 0;
}

#endif

} // namespace recording
