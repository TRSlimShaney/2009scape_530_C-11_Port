#ifndef RT4_MUSICPLAYER_H
#define RT4_MUSICPLAYER_H

#include "jvm/jvm.h"

namespace rt4 {

class MusicPlayer : public jvm::JObject {
public:
    static int groupId;
    static int titleSong;

    MusicPlayer();
    virtual ~MusicPlayer();

    static void playSong(int songId);
    static void playJingle(int length, int jingleGroupId);
};

} // namespace rt4

#endif
