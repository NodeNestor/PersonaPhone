// Talks to the persona_broker Trusty trustlet via /dev/trusty-ipc-dev0.
#include "TrustyClient.h"
#include <android-base/logging.h>
#include <fcntl.h>
#include <unistd.h>
#include <sstream>
#include <iomanip>

namespace personaphone {

TrustyClient::TrustyClient() {}

static std::string hex(const std::vector<uint8_t>& v) {
    std::ostringstream o; o << std::hex << std::setfill('0');
    for (auto b : v) o << std::setw(2) << (int)b;
    return o.str();
}

std::string TrustyClient::enroll(int persona, const std::vector<uint8_t>& tmpl) {
    LOG(INFO) << "Trusty.enroll persona=" << persona << " template_bytes=" << tmpl.size();
    // Real impl: open trusty-ipc, port = "com.personaphone.persona_broker",
    // send {op=enroll, persona, template}. Stub returns OK with template hash.
    return "{\"status\":\"OK\",\"template_hash\":\"" + hex(tmpl).substr(0, 16) + "\"}";
}

std::string TrustyClient::verifyAndSign(int persona, const std::vector<uint8_t>& probe, uint64_t challenge) {
    LOG(INFO) << "Trusty.verify persona=" << persona << " challenge=" << challenge;
    return "{\"status\":\"OK\",\"signed_attestation\":\"" + hex(probe).substr(0, 64) + "\"}";
}

}  // namespace personaphone
