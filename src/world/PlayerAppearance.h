#ifndef RT4_PLAYERAPPEARANCE_H
#define RT4_PLAYERAPPEARANCE_H

#include <memory>
#include <array>
#include <cstdint>

#include "config/Animation.h"
#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Client;
class RawModel;

// What a player looks like
class PlayerAppearance {
public:
    // Each part of the body is an item (OBJ and its id), a kind of hair, beard, clothes and so on (KIT and
    // its id), or nothing (0).
    enum : int { OBJ = 0x40000000, KIT = INT32_MIN, ID = 0x3FFFFFFF };
    typedef std::array<int, BodyPose::PARTS> Parts;
    typedef std::array<int, 5> Colors;  // of the hair, body, legs, feet and skin

    // The features to choose from, as IdkType has them, and the part of the body each is
    static const int FEATURES = 8;
    static const int MALE_FEATURES[FEATURES], FEMALE_FEATURES[FEATURES], FEATURE_PARTS[FEATURES];

    int npcId = 0;  // what the player looks like instead, or -1
    int64_t checksum = 0;
    Colors colors{{}};
    bool gender = false;  // true for a woman

    static Parts usualParts(Client& client, bool female);
    void set(Client& client, const Colors& newColors, int newNpcId, bool female, const Parts& newParts, int newBasId);
    void setGender(Client& client, bool female);
    void setColor(Client& client, int part, int color);
    void setKit(Client& client, int feature, int kit);

    // Null as long as something isn't loaded
    Ref<Model> getBodyModel(Client& client, const BodyPose& pose);
    Ref<Model> getHeadModel(Client& client, const AnimationFrame& at);
    Ref<Model> getHeadModel(Client& client, int jaw, int beard, int hair, const AnimationFrame& at) const;  // of these kits
    int getAppearanceHash(Client& client) const;


private:
    Parts parts_{{}};
    int basId_ = 0;
    int64_t lastKey_ = 0;  // of the last body model made

    void updateChecksum(Client& client);
    void recolor(Client& client, RawModel& model) const;
    Ref<Model> makeBody(Client& client, const Parts& parts, bool isFar) const;
};

// The bodies and heads that were made last, and the colors that there are
class PlayerModels {
public:
    PlayerModels();
    ~PlayerModels();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;

    void useColorsOf(int game);
    int colorCount(int part);  // that can be chosen

    void clean();
    void removeOld();
    void removeUnused();  // bodies not drawn since the last time
    void clear();
    int count();
};

} // namespace rt4

#endif
