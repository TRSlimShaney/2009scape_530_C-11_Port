#ifndef RT4_MIXERPCMSTREAM_H
#define RT4_MIXERPCMSTREAM_H

#include "jvm/jvm.h"
#include "rt4/PcmStream.h"

namespace rt4 {

class LinkedList;
class MixerListener;
class Node;

class MixerPcmStream : public PcmStream {
public:
    jvm::Ref<LinkedList> subStreams;
    jvm::Ref<LinkedList> listeners;
    int samplePosition = 0;
    int nextListenerTime = -1;

    MixerPcmStream();
    virtual ~MixerPcmStream();

    static void insertBefore(jvm::Ref<Node> node, jvm::Ref<Node> before);
    void removeListener(jvm::Ref<MixerListener> listener);
    void addSubStream(jvm::Ref<PcmStream> stream);  // synchronized
    virtual void read(jvm::JArray<int> buf, int offset, int len) override;  // ([III)V; synchronized
    void advanceListeners();
    virtual jvm::Ref<PcmStream> firstSubStream() override;
    void skipSubStreams(int len);
    void readSubStreams(jvm::JArray<int> buf, int offset, int len);
    void removeSubStream(jvm::Ref<PcmStream> stream);  // synchronized
    virtual int getActiveChannelCount() override;
    virtual void skip(int len) override;  // synchronized
    virtual jvm::Ref<PcmStream> nextSubStream() override;
    void insertListenerSorted(jvm::Ref<Node> cursor, jvm::Ref<MixerListener> listener);
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
