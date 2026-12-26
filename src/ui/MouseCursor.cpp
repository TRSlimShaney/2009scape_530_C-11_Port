#include "ui/MouseCursor.h"

#include "config/CursorType.h"
#include "config/CursorTypeList.h"
#include "config/Preferences.h"
#include "core/Object.h"
#include "graphics/SoftwareSprite.h"
#include "platform/Window.h"

namespace rt4 {

int MouseCursor::ofScripts = -1;
int MouseCursor::shown = -1;

void MouseCursor::show(int id) {
    if (!Preferences::cursorsEnabled) id = -1;
    if (id == shown) return;
    const Ref<CursorType> type = id == -1 ? Ref<CursorType>() : CursorTypeList::get(id);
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
