#include "script/ScriptCalls.h"

#include <algorithm>
#include <utility>

namespace rt4 {

ScriptCall ScriptCalls::get(Event event) const {
    if (!has(event)) return nullptr;
    return std::find_if(entries_.begin(), entries_.end(), [event](const Entry& entry) { return entry.event == event; })->call;
}

void ScriptCalls::set(Event event, const ScriptCall& call) {
    if (call == nullptr && !has(event)) return;
    if (call != nullptr && has(event)) {
        std::find_if(entries_.begin(), entries_.end(), [event](const Entry& entry) { return entry.event == event; })->call = call;
        return;
    }
    UniqueArray<Entry> changed(entries_.length() + (call != nullptr ? 1 : -1));
    int count = 0;
    for (const Entry& entry : entries_) {
        if (entry.event != event) changed[count++] = entry;
    }
    if (call != nullptr) changed[count] = Entry{event, call};
    entries_ = std::move(changed);
    present_ ^= 1u << event;
}

} // namespace rt4
