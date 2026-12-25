#include "rt4/FontMetricsList.h"

#include "rt4/Font.h"
#include "rt4/IndexedSprite.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareFont.h"
#include "rt4/Sprites.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> FontMetricsList::fontMetrics;

FontMetricsList::FontMetricsList() {
}

FontMetricsList::~FontMetricsList() {
}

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

// static initializers, in Java's textual order
void FontMetricsList::clinit() {
    fontMetrics = jnew<SoftLruHashTable>(4);
}

} // namespace rt4
