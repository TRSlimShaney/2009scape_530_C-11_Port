// Not in the original: models with fewer triangles, for a console: two for each model that people wear or animals are made
// of, and one for things that stand by themselves. They are kept in MediaFiles, and rt4-media makes them all. One that is
// missing there, or that was made from a model that has changed since, is made while the game goes on, a little at a time;
// until then the whole model is shown.
#ifndef RT4_SIMPLEMODELS_H
#define RT4_SIMPLEMODELS_H

#include <cstdint>
#include <deque>

#include "core/Array.h"
#include "core/Object.h"
#include "core/Owned.h"
#include "graphics/SimpleModel.h"

namespace rt4 {

class Js5;
class RawModel;

class SimpleModels {
public:
    SimpleModels();
    ~SimpleModels();

    bool isOn = false;  // without it what is near is whole
    // The simple one, or the whole one for as long as there is none; null if that isn't there, either. Without MediaFiles
    // (in tests) it is made at once.
    Ref<RawModel> get(Js5& models, int id, SimpleModel::Detail detail);
    Ref<RawModel> get(Js5& models, int id, bool isFar);
    void work();  // each cycle: on the one that is being made

    bool has(Js5& models, int id, SimpleModel::Detail detail);   // one that is up to date
    bool make(Js5& models, int id, SimpleModel::Detail detail);  // at once; false if there is no such model
    int waiting() const { return (int)wanted_.size(); }

private:
    static const int STEP = 12;  // vertices that are merged in a cycle

    enum Found { NONE, WHOLE, SIMPLE };  // WHOLE: the model is simple enough as it is; kept as no bytes
    struct Wanted {
        Borrowed<Js5> models;
        int id;
        SimpleModel::Detail detail;
    };

    std::deque<Wanted> wanted_;  // the first is being made
    Owned<SimpleModel::Maker> maker_;

    Found find(const Wanted& one, Ref<RawModel>* simple);
    void keep(const Wanted& one, const RawModel& whole, const RawModel& simple);
};

} // namespace rt4

#endif
