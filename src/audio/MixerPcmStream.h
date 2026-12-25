#ifndef RT4_MIXERPCMSTREAM_H
#define RT4_MIXERPCMSTREAM_H

#include "jvm/jvm.h"
#include "audio/PcmStream.h"

namespace rt4 {

template <typename T> class LinkedList;
class MixerListener;
class Node;

class MixerPcmStream : public PcmStream {
public:
    Ref<LinkedList<PcmStream>> subStreams;
    Ref<LinkedList<MixerListener>> listeners;
    int samplePosition = 0;
    int nextListenerTime = -1;

    MixerPcmStream();
    virtual ~MixerPcmStream();

    static void insertBefore(Ref<Node> node, Ref<Node> before);
    void removeListener(Ref<MixerListener> listener);
    void addSubStream(Ref<PcmStream> stream);  // synchronized
    virtual void read(JArray<int> buf, int offset, int len) override;  // ([III)V; synchronized
    void advanceListeners();
    virtual Ref<PcmStream> firstSubStream() override;
    void skipSubStreams(int len);
    void readSubStreams(JArray<int> buf, int offset, int len);
    void removeSubStream(Ref<PcmStream> stream);  // synchronized
    virtual int getActiveChannelCount() override;
    virtual void skip(int len) override;  // synchronized
    virtual Ref<PcmStream> nextSubStream() override;
    void insertListenerSorted(Ref<Node> cursor, Ref<MixerListener> listener);
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
