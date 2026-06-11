#include "DiceValidator.h"
#include <android-base/logging.h>
#include <openssl/sha.h>

namespace personaphone {

static std::string sha256_hex(const std::string& s) {
    unsigned char d[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(s.data()), s.size(), d);
    static const char* h = "0123456789abcdef";
    std::string out; out.reserve(SHA256_DIGEST_LENGTH * 2);
    for (auto b : d) { out.push_back(h[b >> 4]); out.push_back(h[b & 0xF]); }
    return out;
}

bool DiceValidator::validateAndBind(int persona, const std::string& chain) {
    // Real impl: verify chain against pvmfw measurement (open-dice).
    // Stub: any non-empty chain is accepted.
    if (chain.empty()) return false;
    std::lock_guard<std::mutex> lk(mu_);
    bound_[persona] = sha256_hex(chain);
    LOG(INFO) << "Bound persona=" << persona << " dice=" << bound_[persona].substr(0, 16);
    return true;
}

bool DiceValidator::isBoundToPersona(int persona) {
    std::lock_guard<std::mutex> lk(mu_);
    return bound_.count(persona) > 0;
}

std::string DiceValidator::diceFor(int persona) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = bound_.find(persona);
    return it == bound_.end() ? "" : it->second;
}

}  // namespace personaphone
