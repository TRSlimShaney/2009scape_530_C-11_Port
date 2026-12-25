#include "ui/TitleScreen.h"

#include "cache/Js5.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteLoader.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

bool TitleScreen::loaded;
Ref<Sprite> TitleScreen::titleBg;
Ref<IndexedSprite> TitleScreen::logo;
int TitleScreen::bgId = -1;
int TitleScreen::logoId = -1;

void TitleScreen::load(Ref<Js5> archive) {
    if (loaded) {
        return;
    }
    if (GlRenderer::enabled) {
        GlRaster::clear();
    } else {
        SoftwareRaster::clear();
    }
    int height = GameShell::canvasHeight;
    int width = height * 956 / 503;
    titleBg = SpriteLoader::loadSpriteAutoDetect(archive, bgId);
    titleBg->renderResized((GameShell::canvasWidth - width) / 2, 0, width, height);
    logo = SpriteLoader::loadIndexedSpriteAutoDetect(logoId, archive);
    logo->renderTransparent(GameShell::canvasWidth / 2 - logo->width / 2, 18);
    loaded = true;
}

void TitleScreen::clear() {
    if (loaded) {
        logo = nullptr;
        loaded = false;
        titleBg = nullptr;
    }
}

void TitleScreen::init(Ref<Js5> archive) {
    bgId = archive->getGroupId("titlebg");
    logoId = archive->getGroupId("logo");
}

int TitleScreen::getReady(Ref<Js5> archive) {
    int ready = 0;
    if (archive->isFileReady(bgId)) {
        ready++;
    }
    if (archive->isFileReady(logoId)) {
        ready++;
    }
    return ready;
}

int TitleScreen::getTotal() {
    return 2;
}

} // namespace rt4
