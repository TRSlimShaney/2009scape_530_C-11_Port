#ifndef RT4_MIDIDECODER_H
#define RT4_MIDIDECODER_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class MidiDecoder : public jvm::JObject {
public:
    static jvm::JArray<int8_t> STATUS_LENGTHS;
    jvm::JArray<int> times;
    jvm::JArray<int> positions;
    int division{};
    jvm::JArray<int> startPositions;
    int64_t startMillis{};
    jvm::JArray<int> statuses;
    int tempo{};
    jvm::Ref<Buffer> buffer;  // initializer not ported

    MidiDecoder();
    explicit MidiDecoder(jvm::JArray<int8_t> bytes);
    virtual ~MidiDecoder();

    int64_t getTimeMillis(int time_);
    bool hasNextTrack();
    void setStartMillis(int64_t millis);
    bool isValid();
    int getTrackCount();
    int getNextEvent(int track);
    void loadTrackPosition(int track);
    void addDeltaTime(int track);
    int getNextEvent(int track, int status);
    int getNextEventInternal(int track);
    void init(jvm::JArray<int8_t> bytes);
    void saveTrackPosition(int track);
    int getNextTrack();
    void release();
    void loadEndOfTrackPosition();

    static void clinit();
};

} // namespace rt4

#endif
