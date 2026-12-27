#include "graphics/FontMetricsList.h"

#include "client/Client.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "graphics/Font.h"
#include "graphics/IndexedSprite.h"
#include "graphics/Sprites.h"

namespace rt4 {


FontMetricsList::FontMetricsList(Client& client) : client_(client) {}

Ref<FontMetrics> FontMetricsList::get(int id) {
    Ref<FontMetrics> font = fontMetrics.get(id);
    if (font != nullptr) return font;
    font = makeRef<FontMetrics>(client_.archives.all[Archives::FONTS]->fetchFile(id, 0));
    font->setNameIcons(client_.sprites.nameIcons);
    fontMetrics.put(font, id);
    return font;
}

} // namespace rt4
