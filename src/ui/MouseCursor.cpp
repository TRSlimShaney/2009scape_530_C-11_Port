#include "ui/MouseCursor.h"

#include "client/Client.h"
#include "config/CursorType.h"
#include "config/CursorTypeList.h"
#include "config/Preferences.h"
#include "core/Object.h"
#include "graphics/SoftwareSprite.h"
#include "platform/Window.h"

namespace rt4 {


void MouseCursor::show(int id) {
    if (!theClient().preferences.cursorsEnabled) id = -1;
    if (id == shown) return;
    const Ref<CursorType> type = id == -1 ? Ref<CursorType>() : theClient().cursorTypes.get(id);
    const Ref<SoftwareSprite> sprite = type == nullptr ? Ref<SoftwareSprite>() : type->getSprite();
    if (sprite != nullptr) {
        platform::setCursor(sprite->toFullImage().data(), sprite->innerWidth, sprite->innerHeight, type->hotSpotX, type->hotSpotY);
        shown = id;
    } else if (shown != -1) {
        platform::setUsualCursor();
        shown = -1;
    }
}

} // namespace rt4
