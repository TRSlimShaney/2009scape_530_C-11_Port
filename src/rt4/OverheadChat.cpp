// rt4/OverheadChat.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/OverheadChat.h"

#include "rt4/JagString.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- OverheadChat ----------------------------------------------------------

jvm::JArray<jint> OverheadChat::COLORS;
constexpr jint OverheadChat::CAPACITY;
jvm::JArray<jint> OverheadChat::textHalfWidths;
jvm::JArray<jint> OverheadChat::textHeights;
jvm::JArray<jint> OverheadChat::effects;
jvm::JArray<jint> OverheadChat::loops;
jvm::JArray<jint> OverheadChat::colors;
jvm::JArray<jint> OverheadChat::screenY;
jvm::JArray<jint> OverheadChat::screenX;
jvm::JArray<jvm::Ref<JagString> > OverheadChat::messages;
jint OverheadChat::size = 0;

OverheadChat::OverheadChat() {
}

OverheadChat::~OverheadChat() {
}

// client!bi.f (B)V
void OverheadChat::loop() {
    jint i = 0;
    for (i = -1; i < PlayerList::size; i++) {
        jint id = 0;
        if (i == -1) {
            id = 2047;
        } else {
            id = PlayerList::ids[i];
        }
        jvm::Ref<Player> player = PlayerList::players[id];
        if (player != nullptr && player->chatLoops > 0) {
            player->chatLoops--;
            if (player->chatLoops == 0) {
                player->chatMessage = nullptr;
            }
        }
    }
    for (i = 0; i < NpcList::size; i++) {
        jint id = NpcList::ids[i];
        jvm::Ref<Npc> npc = NpcList::npcs[id];
        if (npc != nullptr && npc->chatLoops > 0) {
            npc->chatLoops--;
            if (npc->chatLoops == 0) {
                npc->chatMessage = nullptr;
            }
        }
    }
}

// static initializers, in Java's textual order
void OverheadChat::clinit() {
    COLORS = jvm::JArray<jint>{16776960, 16711680, 65280, 65535, 16711935, 16777215};
    textHalfWidths = jvm::JArray<jint>(50);
    textHeights = jvm::JArray<jint>(50);
    effects = jvm::JArray<jint>(50);
    loops = jvm::JArray<jint>(50);
    colors = jvm::JArray<jint>(50);
    screenY = jvm::JArray<jint>(50);
    screenX = jvm::JArray<jint>(50);
    messages = jvm::JArray<jvm::Ref<JagString> >(50);
}


} // namespace rt4
