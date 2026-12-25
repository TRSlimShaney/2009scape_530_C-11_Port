#include "graphics/FontMetricsList.h"

#include "cache/Js5.h"
#include "client/client.h"
#include "core/SoftLruHashTable.h"
#include "graphics/Font.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareFont.h"
#include "graphics/Sprites.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> FontMetricsList::fontMetrics;

Ref<SoftwareFont> FontMetricsList::get(int id) {
    Ref<SoftwareFont> font = jcast<SoftwareFont>(fontMetrics->get((int64_t)id));
    if (font != nullptr) {
        return font;
    }
    JArray<int8_t> data = client::js5Archive13->fetchFile(id, 0);
    font = jnew<SoftwareFont>(data);
    font->setNameIcons(Sprites::nameIcons, nullptr);
    fontMetrics->put(font, (int64_t)id);
    return font;
}

void FontMetricsList::clinit() {
    fontMetrics = jnew<SoftLruHashTable>(4);
}

} // namespace rt4
