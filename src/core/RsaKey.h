#ifndef RT4_CORE_RSAKEY_H
#define RT4_CORE_RSAKEY_H

#include <cstdint>
#include <string>
#include <vector>

namespace rt4 {

// The server's public key: what the client encrypts with it, only the server can read.
class RsaKey {
public:
    RsaKey(const std::string& decimalModulus, uint32_t exponent);

    // Takes and gives the most significant byte first. The number must be smaller than the modulus.
    // A zero byte comes in front where the first bit would be set, as the server takes it for a sign.
    std::vector<uint8_t> encrypt(const std::vector<uint8_t>& number) const;

private:
    typedef std::vector<uint32_t> Words;  // the least significant first, as many as the modulus has

    void addTo(Words& sum, const Words& number) const;  // modulo the modulus, like all here
    Words multiply(const Words& a, const Words& b) const;

    Words modulus_;
    uint32_t exponent_;
};

} // namespace rt4

#endif
