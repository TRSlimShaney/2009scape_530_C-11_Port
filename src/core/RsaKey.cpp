#include "core/RsaKey.h"

#include <stdexcept>

namespace rt4 {

namespace {

bool isLess(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
    for (size_t i = a.size(); i-- > 0;) {
        if (a[i] != b[i]) return a[i] < b[i];
    }
    return false;
}

} // namespace

RsaKey::RsaKey(const std::string& decimalModulus, uint32_t exponent) : exponent_(exponent) {
    for (const char digit : decimalModulus) {
        uint64_t carry = (uint64_t)(digit - '0');
        for (uint32_t& word : modulus_) {
            carry += (uint64_t)word * 10;
            word = (uint32_t)carry;
            carry >>= 32;
        }
        if (carry != 0) modulus_.push_back((uint32_t)carry);
    }
}

void RsaKey::addTo(Words& sum, const Words& number) const {
    uint64_t carry = 0;
    for (size_t i = 0; i < sum.size(); i++) {
        carry += (uint64_t)sum[i] + number[i];
        sum[i] = (uint32_t)carry;
        carry >>= 32;
    }
    if (carry == 0 && isLess(sum, modulus_)) return;
    int64_t borrow = 0;
    for (size_t i = 0; i < sum.size(); i++) {
        borrow += (int64_t)sum[i] - modulus_[i];
        sum[i] = (uint32_t)borrow;
        borrow >>= 32;
    }
}

RsaKey::Words RsaKey::multiply(const Words& a, const Words& b) const {
    Words product(modulus_.size(), 0);
    for (size_t bit = a.size() * 32; bit-- > 0;) {
        addTo(product, Words(product));
        if ((a[bit / 32] >> (bit % 32) & 1) != 0) addTo(product, b);
    }
    return product;
}

std::vector<uint8_t> RsaKey::encrypt(const std::vector<uint8_t>& number) const {
    Words base(modulus_.size(), 0);
    for (size_t i = 0; i < number.size(); i++) {
        const uint8_t byte = number[number.size() - 1 - i];
        if (byte == 0) continue;
        if (i / 4 >= base.size()) throw std::invalid_argument("too long for the RSA key");
        base[i / 4] |= (uint32_t)byte << (i % 4 * 8);
    }
    if (!isLess(base, modulus_)) throw std::invalid_argument("too long for the RSA key");

    Words power(modulus_.size(), 0);
    power[0] = 1;
    for (int bit = 31; bit >= 0; bit--) {
        power = multiply(power, power);
        if ((exponent_ >> bit & 1) != 0) power = multiply(power, base);
    }

    std::vector<uint8_t> bytes;
    for (size_t i = power.size() * 4; i-- > 0;) {
        const uint8_t byte = (uint8_t)(power[i / 4] >> (i % 4 * 8));
        if (bytes.empty() && byte == 0 && i > 0) continue;
        if (bytes.empty() && byte >= 0x80) bytes.push_back(0);
        bytes.push_back(byte);
    }
    return bytes;
}

} // namespace rt4
