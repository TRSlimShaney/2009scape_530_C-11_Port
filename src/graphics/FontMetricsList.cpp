#include "graphics/FontMetricsList.h"

#include "cache/Js5.h"
#include "client/client.h"
#include "graphics/Font.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareFont.h"
#include "graphics/Sprites.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<SoftwareFont>> FontMetricsList::fontMetrics(4);

Ref<SoftwareFont> FontMetricsList::get(int id) {
    Ref<SoftwareFont> font = fontMetrics.get((int64_t)id);
    if (font != nullptr) {
        return font;
    }
    Array<int8_t> data = client::js5Archive13->fetchFile(id, 0);
    font = makeRef<SoftwareFont>(data);
    font->setNameIcons(Sprites::nameIcons, nullptr);
    fontMetrics.put(font, (int64_t)id);
    return font;
}

} // namespace rt4
