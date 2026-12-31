#ifndef RT4_SCRIPT_SCRIPTCALLS_H
#define RT4_SCRIPT_SCRIPTCALLS_H

#include <cstdint>

#include "core/UniqueArray.h"
#include "script/ScriptValue.h"

namespace rt4 {

// The scripts that a component runs when something happens. There are many such things, and a component has scripts for
// few of them.
class ScriptCalls {
public:
    enum Event {
        LOAD, TIMER, RESIZE, WIDGETS_OPEN_CLOSE, DIALOG_ABORT, MINIMAP_UNLOCK,
        MOUSE_OVER, MOUSE_REPEAT, MOUSE_LEAVE, CLICK_REPEAT, DRAG, HOLD, RELEASE, SCROLL,
        DRAG_START, DRAG_RELEASE, OPTION_CLICK, USE, USE_WITH, KEY,
        VARP_TRANSMIT, VARC_TRANSMIT, VARCSTR_TRANSMIT, INV_TRANSMIT, STAT_TRANSMIT,
        MSG, FRIEND_TRANSMIT, CLAN_TRANSMIT, STOCK_TRANSMIT, MISC_TRANSMIT
    };

    bool has(Event event) const { return (present_ >> event & 1) != 0; }
    ScriptCall get(Event event) const;  // or null
    void set(Event event, const ScriptCall& call);

private:
    struct Entry { Event event; ScriptCall call; };

    uint32_t present_ = 0;  // a bit for each event
    UniqueArray<Entry> entries_;
};

} // namespace rt4

#endif
