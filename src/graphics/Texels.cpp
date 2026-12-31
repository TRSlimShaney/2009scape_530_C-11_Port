#include "graphics/Texels.h"

#include <algorithm>
#include <climits>
#include <map>
#include <vector>

namespace rt4 {

namespace {

const int MOST = 256;

struct Color {
    int rgb, count;
    int part(int i) const { return rgb >> (16 - 8 * i) & 0xFF; }
};

// Colors that become one
struct Box {
    std::vector<Color> colors;
    int widest = 0;    // which part differs most
    int64_t error = 0; // squared, from the average, of all pixels
    int average = 0;

    explicit Box(std::vector<Color> of) : colors(std::move(of)) {
        int64_t most = -1;
        for (int i = 0; i < 3; i++) {
            int64_t count = 0, sum = 0, squares = 0;
            for (const Color& color : colors) {
                const int64_t value = color.part(i);
                count += color.count;
                sum += value * color.count;
                squares += value * value * color.count;
            }
            const int mean = (int)((sum + count / 2) / count);
            const int64_t mine = squares - sum * sum / count;
            average |= mean << (16 - 8 * i);
            error += mine;
            if (mine > most) {
                most = mine;
                widest = i;
            }
        }
    }
};

std::map<int, int> countsOf(const Array<int>& pixels) {
    std::map<int, int> counts;
    for (const int pixel : pixels) counts[pixel]++;
    return counts;
}

} // namespace

int Texels::countColors(const Array<int>& pixels) { return (int)countsOf(pixels).size(); }

Texels Texels::ofPixels(const Array<int>& pixels) {
    std::map<int, int> counts = countsOf(pixels);  // then the place of each color
    std::vector<int> colors;
    if ((int)counts.size() <= MOST) {
        for (auto& each : counts) {
            each.second = (int)colors.size();
            colors.push_back(each.first);
        }
    } else {
        // The box with the largest error is cut in two, again and again.
        if (counts.count(0) != 0) colors.push_back(0);
        std::vector<Color> all;
        for (const auto& each : counts) if (each.first != 0) all.push_back({each.first, each.second});
        std::vector<Box> boxes;
        boxes.emplace_back(all);
        const size_t most = MOST - colors.size();
        while (boxes.size() < most) {
            const auto worst = std::max_element(boxes.begin(), boxes.end(), [](const Box& a, const Box& b) { return a.error < b.error; });
            if (worst->error == 0) break;
            std::vector<Color> left = worst->colors, right;
            const int by = worst->widest, middle = worst->average >> (16 - 8 * by) & 0xFF;
            const auto cut = std::partition(left.begin(), left.end(), [&](const Color& color) { return color.part(by) <= middle; });
            right.assign(cut, left.end());
            left.erase(cut, left.end());
            if (left.empty() || right.empty()) {  // all but alike, and rounded
                worst->error = 0;
                continue;
            }
            *worst = Box(std::move(left));
            boxes.emplace_back(std::move(right));
        }
        for (const Box& box : boxes) colors.push_back(std::max(box.average, 1));
        const int first = colors[0] == 0 ? 1 : 0;
        for (auto& each : counts) {
            if (each.first == 0) {
                each.second = 0;
                continue;
            }
            int nearest = INT_MAX;
            for (int i = first; i < (int)colors.size(); i++) {
                int distance = 0;
                for (int shift = 0; shift <= 16; shift += 8) {
                    const int by = (each.first >> shift & 0xFF) - (colors[(size_t)i] >> shift & 0xFF);
                    distance += by * by;
                }
                if (distance >= nearest) continue;
                nearest = distance;
                each.second = i;
            }
        }
    }
    Texels result(Array<int>((int)colors.size()), Array<int8_t>(pixels.length()));
    std::copy(colors.begin(), colors.end(), result.colors.begin());
    for (int i = 0; i < pixels.length(); i++) result.places[i] = (int8_t)counts[pixels[i]];
    return result;
}

} // namespace rt4
