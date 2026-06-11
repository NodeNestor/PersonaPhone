#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace personaphone {

class TrustyClient {
public:
    TrustyClient();
    std::string enroll(int persona, const std::vector<uint8_t>& templ);
    std::string verifyAndSign(int persona, const std::vector<uint8_t>& probe, uint64_t challenge);
};

}  // namespace personaphone
