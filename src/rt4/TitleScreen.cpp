// rt4/TitleScreen.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TitleScreen -----------------------------------------------------------

jvm::Ref<JagString> TitleScreen::TITLEBG;
jvm::Ref<JagString> TitleScreen::LOGO;
jboolean TitleScreen::loaded;
jvm::Ref<Sprite> TitleScreen::titleBg;
jvm::Ref<IndexedSprite> TitleScreen::logo;
jint TitleScreen::bgId = -1;
jint TitleScreen::logoId = -1;

TitleScreen::TitleScreen() {
}

TitleScreen::~TitleScreen() {
}

// client!oi.a (Lclient!ve;B)V
void TitleScreen::load(jvm::Ref<Js5> archive) {
    if (TitleScreen::loaded) {
        return;
    }
    if (GlRenderer::enabled) {
        GlRaster::clear();
    } else {
        SoftwareRaster::clear();
    }
    jint height = GameShell::canvasHeight;
    jint width = height * 956 / 503;
    TitleScreen::titleBg = SpriteLoader::loadSpriteAutoDetect(archive, TitleScreen::bgId);
    TitleScreen::titleBg->renderResized((GameShell::canvasWidth - width) / 2, 0, width, height);
    TitleScreen::logo = SpriteLoader::loadIndexedSpriteAutoDetect(TitleScreen::logoId, archive);
    TitleScreen::logo->renderTransparent(GameShell::canvasWidth / 2 - TitleScreen::logo->width / 2, 18);
    TitleScreen::loaded = true;
}

// client!je.f (B)V
void TitleScreen::clear() {
    if (TitleScreen::loaded) {
        TitleScreen::logo = nullptr;
        TitleScreen::loaded = false;
        TitleScreen::titleBg = nullptr;
    }
}

// client!nd.a (ILclient!ve;)V
void TitleScreen::init(jvm::Ref<Js5> archive) {
    TitleScreen::bgId = archive->getGroupId(TitleScreen::TITLEBG);
    TitleScreen::logoId = archive->getGroupId(TitleScreen::LOGO);
}

// client!lk.a (ILclient!ve;)I
jint TitleScreen::getReady(jvm::Ref<Js5> archive) {
    jint ready = 0;
    if (archive->isFileReady(TitleScreen::bgId)) {
        ready++;
    }
    if (archive->isFileReady(TitleScreen::logoId)) {
        ready++;
    }
    return ready;
}

// client!ia.a (I)I
jint TitleScreen::getTotal() {
    return 2;
}

// static initializers, in Java's textual order
void TitleScreen::clinit() {
    TITLEBG = JagString::parse(jvm::String("titlebg"));
    LOGO = JagString::parse(jvm::String("logo"));
}


} // namespace rt4
