#include "config/ObjPicture.h"

#include "client/Client.h"
#include <cstdint>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "core/Arithmetic.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/Text.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareModel.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"

namespace rt4 {

namespace {

const int YELLOW = 0xFFFF00;

Text countText(int count) {
    if (count < 100000) return "<col=ffff00>" + Text::number(count) + "</col>";
    if (count < 10000000) return "<col=ffffff>" + Text::number(count / 1000) + LocalizedText::of(Phrase::THOUSAND) + "</col>";
    return "<col=00ff80>" + Text::number(count / 1000000) + LocalizedText::of(Phrase::MILLION) + "</col>";
}

void drawModel(SoftwareModel& model, const ObjType& obj, int zoom) {
    const int sin = (Wrapping(MathUtils::sin.at(obj.xAngle2D)) * zoom) >> 16, cos = (MathUtils::cos.at(obj.xAngle2D) * zoom) >> 16;
    model.draw(obj.yAngle2D, obj.zAngle2D, obj.xAngle2D, obj.xOffset2D, sin + obj.yOffset2D - model.getMinY() / 2, obj.yOffset2D + cos, -1);
}

// onNote: smaller, as it is drawn on a bank note
Ref<SoftwareSprite> draw(int outline, int id, bool showsCount, int count, int shadow, bool onNote) {
    const Ref<ObjType> obj = theClient().objTypes.get(id)->getCountVariant(count);
    const Ref<SoftwareModel> model = obj->getInvModel();
    if (model == nullptr) return nullptr;
    const bool isNote = obj->certtemplate != -1, isLent = !isNote && obj->lentTemplate != -1;
    Ref<SoftwareSprite> other;  // what is on the note, or the thing that is lent
    if (isNote) other = draw(ObjPicture::BLACK, obj->certlink, false, 10, 0, true);
    else if (isLent) other = draw(outline, obj->lentLink, false, count, shadow, false);
    if ((isNote || isLent) && other == nullptr) return nullptr;

    const Ref<SoftwareSprite> own = makeRef<SoftwareSprite>(ObjPicture::WIDTH, ObjPicture::HEIGHT);
    const auto drawOnto = [](const SoftwareSprite& sprite) { theClient().raster.setSize(sprite.pixels, ObjPicture::WIDTH, ObjPicture::HEIGHT); };
    const SoftwareRaster::SavedTarget saved(theClient().raster);
    drawOnto(*own);
    theClient().rasteriser.prepare();
    theClient().rasteriser.setCenter(16, 16);
    theClient().rasteriser.smoothShading = true;
    drawModel(*model, *obj, onNote ? truncToInt(obj->zoom2d * 1.5) : outline == ObjPicture::WHITE ? truncToInt(obj->zoom2d * 1.04) : obj->zoom2d);
    if (outline >= ObjPicture::BLACK) own->drawOutline(1);
    if (outline >= ObjPicture::WHITE) own->drawOutline(0xFFFFFF);
    drawOnto(*own);
    if (shadow != 0) own->drawShadow(shadow);
    if (isNote) {
        other->render(0, 0);
    } else if (isLent) {
        drawOnto(*other);
        own->render(0, 0);
    }
    if (showsCount && (obj->stackable == 1 || count != 1) && count != -1) theClient().objTypes.font->renderLeft(countText(count), 0, 9, YELLOW, 1);
    return isLent ? other : own;
}

} // namespace

Ref<Sprite> ObjPicture::get(int outline, int obj, bool showsCount, int count, int shadow) {
    const int look = (showsCount ? 65536 : 0) + obj + (outline << 17) + (shadow << 19);
    const int64_t key = look * INT64_C(3849834839) + count * INT64_C(3147483667);
    Ref<Sprite> picture = theClient().objTypes.objectSpriteCache.get(key);
    if (picture != nullptr) return picture;
    theClient().rasteriser.replacedTexture = false;
    const Ref<SoftwareSprite> drawn = draw(outline, obj, showsCount, count, shadow, false);
    if (drawn == nullptr) return nullptr;
    theClient().rasteriser.prepare();
    theClient().rasteriser.smoothShading = false;
    picture = Sprite::forRenderer(drawn);
    if (!theClient().rasteriser.replacedTexture) theClient().objTypes.objectSpriteCache.put(picture, key);
    return picture;
}

} // namespace rt4
