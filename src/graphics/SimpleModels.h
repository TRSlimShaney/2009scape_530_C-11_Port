// Not in the original: models with fewer triangles, for a console. They are made ahead of the game, two
// for each model that people wear or animals are made of, and one for things that stand by themselves, and kept on the hard drive beside the game's files: rt4-media
// makes them all. One that is missing, or that was made from a model that has changed since, is made while the game goes on,
// a little at a time; until then the whole model is shown.
#ifndef RT4_SIMPLEMODELS_H
#define RT4_SIMPLEMODELS_H

#include <cstdint>
#include <deque>
#include <string>

#include "core/Array.h"
#include "core/Object.h"
#include "core/Owned.h"
#include "graphics/SimpleModel.h"

namespace rt4 {

class Cache;
class FileOnDisk;
class Js5;
class RawModel;

class SimpleModels {
public:
    SimpleModels();
    ~SimpleModels();

    static const int DETAILS = 3;
    static const char* const DATA;  // the names of the files
    static const char* const INDEX[DETAILS];
    static const int64_t MOST = 256 << 20;  // bytes

    template <typename Open>
    void open(const Open& file) { open(file(DATA), file(INDEX[0]), file(INDEX[1]), file(INDEX[2])); }
    void close();

    bool isOn = false;  // without it what is near is whole. Once open it is
    // The simple one, or the whole one for as long as there is none; null if that isn't there, either. Without the files
    // (in tests) it is made at once.
    Ref<RawModel> get(Js5& models, int id, SimpleModel::Detail detail);
    Ref<RawModel> get(Js5& models, int id, bool isFar);
    void work();  // each cycle: on the one that is being made

    bool has(Js5& models, int id, SimpleModel::Detail detail);   // one that is up to date
    bool make(Js5& models, int id, SimpleModel::Detail detail);  // at once; false if there is no such model
    int made = 0;  // since the start
    int waiting() const { return (int)wanted_.size(); }

private:
    static const int STEP = 12;  // vertices that are merged in a cycle

    enum Found { NONE, WHOLE, SIMPLE };  // WHOLE: the model is simple enough as it is
    struct Wanted {
        Borrowed<Js5> models;
        int id;
        SimpleModel::Detail detail;
    };

    Owned<FileOnDisk> dataFile_, indexFiles_[DETAILS];
    Owned<Cache> caches_[DETAILS];
    std::deque<Wanted> wanted_;  // the first is being made
    Owned<SimpleModel::Maker> maker_;

    void open(Owned<FileOnDisk> data, Owned<FileOnDisk> nearIndex, Owned<FileOnDisk> farIndex, Owned<FileOnDisk> sceneryIndex);
    Found find(const Wanted& one, Ref<RawModel>* simple);
    void keep(const Wanted& one, const RawModel& whole, const RawModel& simple);
};

} // namespace rt4

#endif
