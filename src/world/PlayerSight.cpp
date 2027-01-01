#include "world/PlayerSight.h"

#include <cmath>

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "core/Arithmetic.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#include "platform/OpenGL.h"
#include "world/Player.h"

namespace rt4 {

namespace {

const int MARK = Rasteriser::MARK;
const int FEWEST = 8;          // marks or pixels: with less than these there is no telling
const int HIDDEN_AFTER = 3;    // frames
const float BOARD_WIDTH = 0.13f;  // to each side, for a height of 1
const float BOARD_AHEAD = 48;  // so that the player's own body isn't before it

// On a player of height 1 and as wide as most: the head, the body with the arms, and the legs
struct Spot { float x, y; };
const Spot SPOTS[] = {
    {-.03f, .07f}, {.03f, .07f},
    {-.13f, .22f}, {-.05f, .22f}, {.05f, .22f}, {.13f, .22f},
    {-.13f, .31f}, {-.05f, .31f}, {.05f, .31f}, {.13f, .31f},
    {-.13f, .40f}, {-.05f, .40f}, {.05f, .40f}, {.13f, .40f},
    {-.13f, .49f}, {-.05f, .49f}, {.05f, .49f}, {.13f, .49f},
    {-.06f, .63f}, {.06f, .63f}, {-.06f, .77f}, {.06f, .77f}, {-.06f, .91f}, {.06f, .91f},
};

} // namespace

PlayerSight::PlayerSight(Client& client) : client_(client), isOn(ConsoleProfile::isOn()) {}
PlayerSight::~PlayerSight() = default;

// Hidden with up to a tenth in sight for a few frames, and drawn again with more than a sixth.
void PlayerSight::judge(Player& player, int seen, int all) {
    if (all < FEWEST || seen * 10 > all) player.framesHidden = 0;
    else if (player.framesHidden < HIDDEN_AFTER) player.framesHidden++;
    if (player.framesHidden == HIDDEN_AFTER) player.isHidden = true;
    else if (all < FEWEST || seen * 6 > all) player.isHidden = false;
}

void PlayerSight::look(Player& player, const Place& place) {
    if (!isOn) return;
    if (!client_.gl.enabled) return mark(player, place);
    looks_.push_back({Ref<Player>(&player), 0, 0, place, client_.gl.getDepthBiasDistance(), client_.gl.getDepthBias(), player.getModelHeight()});
}

void PlayerSight::mark(const Player& player, const Place& at) {
    const Rasteriser& rasteriser = client_.rasteriser;
    const Wrapping x = at.x, y = at.y;
    const int right = (y * at.yawSin + x * at.yawCos) >> 16, ahead = (y * at.yawCos - x * at.yawSin) >> 16;
    const auto project = [&](int height, int& row) {
        const int depth = (Wrapping(height) * at.pitchSin + Wrapping(ahead) * at.pitchCos) >> 16;
        if (depth < 50) return false;
        row = rasteriser.centerY + (rasteriser.zoomed((Wrapping(height) * at.pitchCos - Wrapping(ahead) * at.pitchSin) >> 16) << 9) / depth;
        return true;
    };
    int head = 0, feet = 0;
    looks_.push_back({Ref<Player>(const_cast<Player*>(&player)), (int)marks_.size(), 0, at, 0, 0, 0});
    if (!project(at.height - player.getModelHeight(), head) || !project(at.height, feet)) return;
    const int depth = (Wrapping(at.height) * at.pitchSin + Wrapping(ahead) * at.pitchCos) >> 16;
    const int middle = rasteriser.centerX + (rasteriser.zoomedAcross(right) << 9) / depth;
    const float size = (float)player.getModelHeight() * 2 * (float)rasteriser.zoomAcross / (float)depth, length = (float)(feet - head);
    for (const Spot& spot : SPOTS) {
        const int column = middle + (int)std::floor(spot.x * size), row = head + (int)std::floor(spot.y * length);
        if (column < 0 || column >= rasteriser.width || row < 0 || row >= rasteriser.height) continue;
        const int pixel = (client_.raster.clipTop + row) * client_.raster.width + client_.raster.clipLeft + column;
        client_.rasteriser.mark(column, row);
        marks_.push_back(pixel);
        looks_.back().count++;
    }
}

void PlayerSight::finish() {
    hidden_ = 0;
    if (!isOn) return;
    for (const Look& each : looks_) hidden_ += each.player->isHidden;
    if (client_.gl.enabled) return finishHd();
    for (const Look& each : looks_) {
        int seen = 0;
        for (int i = each.first; i < each.first + each.count; i++) seen += (client_.raster.pixels[marks_[i]] & MARK) != 0;
        judge(*each.player, seen, each.count);
    }
    for (const int pixel : marks_) client_.raster.pixels[pixel] &= ~MARK;
    looks_.clear();
    marks_.clear();
}

// The answers come a frame or so later: until then the card isn't asked again.
void PlayerSight::finishHd() {
    if (context_ != client_.glCleaner.contextId) {
        context_ = client_.glCleaner.contextId;
        asked_.clear();
        queries_.clear();
    }
    const auto answer = [](GLuint query, GLenum what) {
        GLuint value = 0;
        glGetQueryObjectuiv(query, what, &value);
        return value;
    };
    if (!asked_.empty()) {
        if (answer(queries_[asked_.size() * 2 - 1], GL_QUERY_RESULT_AVAILABLE) == 0) return looks_.clear();
        for (size_t i = 0; i < asked_.size(); i++) {
            const int seen = (int)answer(queries_[i * 2], GL_QUERY_RESULT), all = (int)answer(queries_[i * 2 + 1], GL_QUERY_RESULT);
            judge(*asked_[i].player, seen, all);
        }
        asked_.clear();
    }
    if (looks_.empty()) return;
    asked_.swap(looks_);
    if (queries_.size() < asked_.size() * 2) {
        const size_t before = queries_.size();
        queries_.resize(asked_.size() * 2);
        glGenQueries((GLsizei)(queries_.size() - before), &queries_[before]);
    }
    const float distanceBefore = client_.gl.getDepthBiasDistance(), biasBefore = client_.gl.getDepthBias();
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    for (const GLenum unit : {GL_TEXTURE1, GL_TEXTURE0}) {
        glActiveTexture(unit);
        for (const GLenum kind : {GL_TEXTURE_2D, GL_TEXTURE_3D, GL_TEXTURE_CUBE_MAP}) glDisable(kind);
    }
    for (const GLenum what : {GL_ALPHA_TEST, GL_BLEND, GL_CULL_FACE, GL_FOG, GL_LIGHTING}) glDisable(what);
    glEnable(GL_DEPTH_TEST);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    for (size_t i = 0; i < asked_.size(); i++) {
        const Look& each = asked_[i];
        const Place& at = each.place;
        client_.gl.setDepthBias(each.biasDistance, each.bias);
        // It faces the camera, and stands somewhat nearer to it.
        const float sin = (float)at.yawSin / 65536, cos = (float)at.yawCos / 65536, side = (float)each.modelHeight * BOARD_WIDTH;
        const float x = (float)at.x + sin * BOARD_AHEAD, y = (float)at.y - cos * BOARD_AHEAD;
        const float bottom = (float)at.height - (float)each.modelHeight * .05f, top = (float)at.height - (float)each.modelHeight * .95f;
        for (int j = 0; j < 2; j++) {
            glDepthFunc(j == 0 ? GL_LEQUAL : GL_ALWAYS);
            glBeginQuery(GL_SAMPLES_PASSED, queries_[i * 2 + j]);
            glBegin(GL_QUADS);
            glVertex3f(x - cos * side, bottom, y - sin * side);
            glVertex3f(x + cos * side, bottom, y + sin * side);
            glVertex3f(x + cos * side, top, y + sin * side);
            glVertex3f(x - cos * side, top, y - sin * side);
            glEnd();
            glEndQuery(GL_SAMPLES_PASSED);
        }
    }
    glPopAttrib();
    client_.gl.setDepthBias(distanceBefore, biasBefore);
}

} // namespace rt4
