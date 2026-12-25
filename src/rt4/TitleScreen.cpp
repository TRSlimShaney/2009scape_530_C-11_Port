#include "rt4/TitleScreen.h"

#include "rt4/GameShell.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<JagString> TitleScreen::TITLEBG;
jvm::Ref<JagString> TitleScreen::LOGO;
bool TitleScreen::loaded;
jvm::Ref<Sprite> TitleScreen::titleBg;
jvm::Ref<IndexedSprite> TitleScreen::logo;
int TitleScreen::bgId = -1;
int TitleScreen::logoId = -1;

TitleScreen::TitleScreen() {
}

TitleScreen::~TitleScreen() {
}

void TitleScreen::load(jvm::Ref<Js5> archive) {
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

void TitleScreen::init(jvm::Ref<Js5> archive) {
    bgId = archive->getGroupId(TITLEBG);
    logoId = archive->getGroupId(LOGO);
}

int TitleScreen::getReady(jvm::Ref<Js5> archive) {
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

// static initializers, in Java's textual order
void TitleScreen::clinit() {
    TITLEBG = JagString::parse(jvm::String("titlebg"));
    LOGO = JagString::parse(jvm::String("logo"));
}

} // namespace rt4
