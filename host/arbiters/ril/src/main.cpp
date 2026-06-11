// personaphone-rild: cellular modem arbitrator.
//
// Owns the Shannon modem via cpif. Multiplexes:
//   - Voice / SMS / IMS  → foreground persona only
//   - Data PDPs          → one per persona, on shared APN if carrier permits
//
// Wire protocol: AIDL-shaped RPCs over vsock port 5002.
// See docs/protocols/ril.md.

#include "../../common/ArbiterCore.h"
#include "ShannonModem.h"
#include "DataPdpMux.h"
#include <android-base/logging.h>

namespace personaphone {

class RilArbiter : public ArbiterCore {
public:
    RilArbiter()
        : ArbiterCore("personaphone-rild", 5002,
                      {.foregroundOnly = false,   // data is multiplexed; voice/sms enforced internally
                       .sendGracePeriod = true,
                       .gracePeriodMs = 200}),
          modem_(std::make_unique<ShannonModem>("/dev/umts_router")),
          mux_(std::make_unique<DataPdpMux>()) {}

    std::string handleRpc(int caller, const std::string& rpc) {
        auto op = extract(rpc, "op");
        if (op == "dial" || op == "send_sms" || op == "answer_call" || op == "ims_register") {
            if (!isForeground(caller)) return "{\"error\":\"NOT_FOREGROUND\"}";
            return modem_->execute(rpc);
        }
        if (op == "data_setup") {
            return mux_->setup(caller, rpc);
        }
        if (op == "signal_strength") {
            return modem_->signalStrength();
        }
        return "{\"error\":\"UNKNOWN_OP\"}";
    }

private:
    static std::string extract(const std::string& json, const char* key) {
        auto pos = json.find(std::string("\"") + key + "\":\"");
        if (pos == std::string::npos) return {};
        auto e = json.find('"', pos + strlen(key) + 4);
        return json.substr(pos + strlen(key) + 4, e - pos - strlen(key) - 4);
    }

    std::unique_ptr<ShannonModem> modem_;
    std::unique_ptr<DataPdpMux>   mux_;
};

}  // namespace personaphone

int main() {
    using personaphone::RilArbiter;
    RilArbiter a;
    a.serve([&](int c, const std::string& r) { return a.handleRpc(c, r); });
    return 0;
}
