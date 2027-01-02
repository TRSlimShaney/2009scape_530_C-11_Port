// Not in the original: what packed models are made of, each array only once, and each model only once. Many walls, fences and
// trees of a town are the same, but each is made and lit by itself. On a console this is about half of the memory they take.
#ifndef RT4_MODELPOOL_H
#define RT4_MODELPOOL_H

#include <cstdint>
#include <cstring>
#include <vector>

#include "core/Array.h"
#include "graphics/SoftwareModel.h"

namespace rt4 {

class ModelPool {
public:
    // The one that is the same, or this one, which has to be packed, and mustn't be changed any more.
    Ref<SoftwareModel> share(const Ref<SoftwareModel>& model);

    void forgetUnused();  // what nobody else has any more
    void clear();
    int models() const { return models_.count; }

private:
    // What is in it is found by its content: in the first free place from that of its hash on
    template <typename T, typename Traits>
    struct Table {
        struct Place {
            T one;
            uint32_t hash;  // so that what is in them needn't be read again when they move
        };
        std::vector<Place> places;
        int count = 0;

        // The same one that is there already, or this one
        T share(const T& one) {
            if ((size_t)(count + 1) * 4 > places.size() * 3) resize(places.empty() ? 64 : places.size() * 2);
            const uint32_t hash = Traits::hash(one);
            size_t at = hash & (places.size() - 1);
            while (places[at].one && (places[at].hash != hash || !Traits::isSame(places[at].one, one))) at = (at + 1) & (places.size() - 1);
            Place& place = places[at];
            if (!place.one) {
                place = {one, hash};
                count++;
            }
            return place.one;
        }
        void forgetUnused() {
            size_t needed = 0;
            for (Place& place : places) {
                if (place.one && Traits::references(place.one) == 1) place.one = nullptr;
                needed += (bool)place.one;
            }
            if (needed == (size_t)count) return;
            count = (int)needed;
            size_t size = 64;
            while (needed * 2 > size) size *= 2;
            resize(size);
        }
        void clear() {
            std::vector<Place>().swap(places);
            count = 0;
        }

    private:
        void resize(size_t size) {
            std::vector<Place> before(std::move(places));
            places.assign(size, Place());
            for (Place& place : before) {  // all of them are different
                if (!place.one) continue;
                size_t at = place.hash & (size - 1);
                while (places[at].one) at = (at + 1) & (size - 1);
                places[at] = std::move(place);
            }
        }
    };

    template <typename T>
    struct OfArray {
        static uint32_t hash(const Array<T>& one) {
            const uint8_t* at = reinterpret_cast<const uint8_t*>(one.data());
            size_t left = (size_t)one.length() * sizeof(T);
            uint32_t all = 2166136261u + (uint32_t)left;
            for (; left >= 4; left -= 4, at += 4) {
                uint32_t four;
                std::memcpy(&four, at, 4);
                all = (all ^ four) * 16777619u;
                all ^= all >> 15;
            }
            for (; left > 0; left--, at++) all = (all ^ *at) * 16777619u;
            return all ^ all >> 13;
        }
        static bool isSame(const Array<T>& a, const Array<T>& b) { return a == b || (a.length() == b.length() && std::memcmp(a.data(), b.data(), (size_t)a.length() * sizeof(T)) == 0); }
        static int references(const Array<T>& one) { return one.references(); }
    };
    struct OfModel {
        static uint32_t hash(const Ref<SoftwareModel>& one);
        static bool isSame(const Ref<SoftwareModel>& a, const Ref<SoftwareModel>& b);
        static int references(const Ref<SoftwareModel>& one) { return one->references(); }
    };

    Table<Ref<SoftwareModel>, OfModel> models_;
    Table<Array<int8_t>, OfArray<int8_t>> bytes_;
    Table<Array<int16_t>, OfArray<int16_t>> shorts_;
    Table<Array<uint16_t>, OfArray<uint16_t>> numbers_;
    Table<Array<SoftwareModel::TexturePlane>, OfArray<SoftwareModel::TexturePlane>> planes_;
};

} // namespace rt4

#endif
