#ifndef RT4_SYNTHFILTER_H
#define RT4_SYNTHFILTER_H

namespace rt4 {

class Buffer;
class SynthEnvelope;

// A filter given by the places of its zeros (side 0) and poles (side 1), which move from one place
// to another while the sound plays. Its factors are multiplied by 65536.
class SynthFilter {
public:
    void decode(Buffer& data, SynthEnvelope& envelope);
    bool isEmpty() const { return pairs_[0] == 0 && pairs_[1] == 0; }

    void compute(float progress);  // from 0 (the first places) to 1
    int gain() const { return fixedGain_; }
    int count(int side) const { return pairs_[side] * 2; }
    int factor(int side, int index) const { return factors_[side][index]; }

private:
    static const int MAX_PAIRS = 15;

    float radiusAt(int side, int pair, float progress) const;
    float angleAt(int side, int pair, float progress) const;

    int pairs_[2] = {};
    int gains_[2] = {};                       // at the start and at the end
    int radii_[2][2][MAX_PAIRS] = {};         // by side, then start or end
    int frequencies_[2][2][MAX_PAIRS] = {};
    int fixedGain_ = 0;
    int factors_[2][2 * MAX_PAIRS] = {};
};

} // namespace rt4

#endif
