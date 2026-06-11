// personaphone-nfcd: NFC arbitrator daemon.
//
// Owns /dev/nq-nci, exposes a vsock service at port 5001 that guest virt-NFC
// HALs connect to. RPCs from the foreground persona are routed to the real
// PN553 controller; background personas get NOT_FOREGROUND back.
//
// On persona switch:
//   - DEINIT the NCI session for outgoing persona (preserves eSE state via
//     standard card-removal NTF)
//   - INIT a fresh session for incoming persona
//
// Wire protocol: line-delimited JSON. See docs/protocols/nfc.md.

#include "../../common/ArbiterCore.h"
#include "PN553.h"
#include <android-base/logging.h>
#include <string>

namespace personaphone {

class NfcArbiter : public ArbiterCore {
public:
    NfcArbiter()
        : ArbiterCore("personaphone-nfcd", 5001,
                      {.foregroundOnly = true,
                       .sendGracePeriod = true,
                       .gracePeriodMs = 200}),
          pn_(std::make_unique<PN553>("/dev/nq-nci")) {}

    std::string handleRpc(int caller, const std::string& rpc) {
        // Expect: {"op":"nci","packet":"<hex>"}
        auto pos = rpc.find("\"packet\":\"");
        if (pos == std::string::npos) return "{\"error\":\"BAD_REQUEST\"}";
        auto e = rpc.find('"', pos + 10);
        auto hex = rpc.substr(pos + 10, e - pos - 10);
        auto pkt = unhex(hex);

        auto resp = pn_->send(pkt);
        return "{\"status\":\"OK\",\"packet\":\"" + hex_(resp) + "\"}";
    }

    void onSwitch(int outgoing, int incoming) {
        if (outgoing >= 0) pn_->deinit();
        if (incoming >= 0) pn_->init();
        setForeground(incoming);
    }

private:
    static std::vector<uint8_t> unhex(const std::string& s) {
        std::vector<uint8_t> out;
        out.reserve(s.size() / 2);
        for (size_t i = 0; i + 1 < s.size(); i += 2)
            out.push_back(std::stoi(s.substr(i, 2), nullptr, 16));
        return out;
    }
    static std::string hex_(const std::vector<uint8_t>& v) {
        static const char* d = "0123456789abcdef";
        std::string s; s.reserve(v.size() * 2);
        for (uint8_t b : v) { s.push_back(d[b >> 4]); s.push_back(d[b & 0xF]); }
        return s;
    }

    std::unique_ptr<PN553> pn_;
};

}  // namespace personaphone

int main() {
    using personaphone::NfcArbiter;
    NfcArbiter arbiter;
    arbiter.serve([&](int caller, const std::string& rpc) {
        return arbiter.handleRpc(caller, rpc);
    });
    return 0;
}
