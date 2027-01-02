// The client's own scene for the chain (Chain.h). What a model always has - its triangles, colors and, unless it moves, its
// corners - is kept the way the vector unit takes it, and only what changes is written for each picture.
#ifndef RT4_PS2_CLIENT_LIVE_H
#define RT4_PS2_CLIENT_LIVE_H

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Chain.h"
#include "Smooth.h"
#include "graphics/SceneShape.h"
#include "graphics/SceneTaker.h"
#include "graphics/SoftwareModel.h"

namespace rt4 {
class ChipPainter;
}

class Live : public rt4::SceneTaker, private rt4::SceneShape::Places {
public:
    Live(rt4::Client& client, rt4::ChipPainter& painter);

    int page = 0;           // where the next picture is drawn
    bool isDrawn = false;   // there is a scene in this picture
    void pictureDone();

    virtual void begin() override;
    virtual void addModel(rt4::SoftwareModel& model, const rt4::ModelView& view, float bias) override;
    virtual void addPlain(bool isFlat, int alpha, const rt4::Rasteriser::Point& a, const rt4::Rasteriser::Point& b, const rt4::Rasteriser::Point& c, int rgb, float bias, bool isGround) override;
    virtual void addTextured(const rt4::TriangleList::Triangle& triangle, int texture, const rt4::Texels& texels, float bias) override;
    virtual void addGround(const GroundCorner (&corners)[3], int texture, float bias) override;
    virtual bool isReady(int texture) override;
    virtual void end() override;
    virtual void forget() override;

    struct Counts {
        uint32_t scenes = 0, models = 0, made = 0, forOne = 0;  // made: to be kept; forOne: for one picture only
        uint32_t uploads = 0, emptied = 0, tooLarge = 0;
        size_t kept = 0, mostKept = 0;  // bytes
    };
    Counts counts;
    const ps2::Pieces::Counts& pieces() const { return pieces_.counts; }
    int textures() const { return (int)slots_.size(); }

private:
    rt4::Client& client_;
    rt4::ChipPainter& painter_;
    ps2::Pieces pieces_;
    Smooth smooth_;

    typedef rt4::SoftwareModel::Identity Identity;
    struct Hash {
        size_t operator()(const Identity& of) const {
            size_t all = 0;
            for (const void* const part : {of.triangles, of.colors, of.vertices, of.alpha, of.textures}) all = all * 31 + (reinterpret_cast<uintptr_t>(part) >> 4);
            return all;
        }
    };
    struct Model {
        rt4::Ref<rt4::SoftwareModel> from;
        ps2::Built built;
        void* memory = nullptr;
        size_t bytes = 0;
        std::vector<scene::Group> groups;
        std::vector<int> textures;  // places in slots_
        bool hasOpaque = false, hasSeeThrough = false;
        std::unique_ptr<rt4::SceneShape> shape;  // only while the processor needs it: it is near, or moves and is seen through
        uint32_t used = 0, shapeUsed = 0;  // in which picture
    };
    std::unordered_map<Identity, std::unique_ptr<Model>, Hash> models_;
    Model forOne_;
    uint32_t picture_ = 1, lastScene_ = 0;

    struct Slot {  // of a texture
        int id;
        rt4::Texels texels;
        int page;
        bool isOpaque;
        uint32_t used;
    };
    std::vector<Slot> slots_;
    int nextPage_;
    int groundTexture_ = -1, groundSlot_ = -1;  // the last one that isReady found in this picture

    struct Run {  // triangles that are alike
        int texture = -1;
        bool isGround = false, isSeeThrough = false;
        bool operator==(const Run& other) const { return texture == other.texture && isGround == other.isGround && isSeeThrough == other.isSeeThrough; }
    };
    Run run_;
    std::vector<scene::Corner> corners_;  // of run_
    struct LateRun {
        Run run;
        size_t corners;
    };
    std::vector<LateRun> lateRuns_;
    std::vector<scene::Corner> late_;  // what is seen through comes when all else up to the next ground is there
    uint32_t lateFirst_ = 0;  // and the models' own, which are in the chain already, but are passed over until then
    uint32_t* lateLast_ = nullptr;
    std::vector<uint64_t> vertices_;  // of a model that moves

    virtual int textureOf(int id, const rt4::Texels& texels, bool isOpaque) override;
    void useTexture(Slot& slot);
    void upload(const Slot& slot, size_t number);
    bool build(const rt4::SceneShape& shape, bool moves, ps2::Room& room, Model& to);
    bool buildInChain(const rt4::SceneShape& shape);
    Model* find(rt4::SoftwareModel& model, bool& moves);
    bool flickers(const Identity& identity) const;
    void place(ps2::Shape shape, const Model& model, const scene::Placement& placement, ps2::Pieces::Reach reach, bool seeThrough);
    void add(const Run& run, scene::Corner (&corners)[3]);
    void closeRun();
    void copy(const Run& run, const scene::Corner* corners, size_t count);
    void linkLate();
    void drawLate();
    void split();
    void drop(Model& model);
    void dropUnused(uint32_t pictures);
    void dropAll();
};

#endif
