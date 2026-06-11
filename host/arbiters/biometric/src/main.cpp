// personaphone-biometricd: per-persona biometric arbitrator.
//
// Each persona has its own enrollment namespace inside Trusty (extended via
// the tee-broker). Foreground-only auth; background returns HW_UNAVAILABLE.
// The DICE chain of the calling pVM is included in the Trusty attestation so
// a persona cannot pretend to be another at enrollment.

#include "../../common/ArbiterCore.h"
#include "FingerprintSensor.h"
#include "TrustyClient.h"
#include <android-base/logging.h>

namespace personaphone {

class BiometricArbiter : public ArbiterCore {
public:
    BiometricArbiter()
        : ArbiterCore("personaphone-biometricd", 5003,
                      {.foregroundOnly = true,
                       .sendGracePeriod = false}),
          sensor_(std::make_unique<FingerprintSensor>("/dev/goodix_fp")),
          trusty_(std::make_unique<TrustyClient>()) {}

    std::string handleRpc(int caller, const std::string& rpc) {
        if (rpc.find("\"op\":\"enroll\"") != std::string::npos) {
            // Capture template, hand to Trusty namespaced by caller's DICE.
            auto tmpl = sensor_->captureEnrollment();
            return trusty_->enroll(caller, tmpl);
        }
        if (rpc.find("\"op\":\"auth\"") != std::string::npos) {
            if (!isForeground(caller)) return "{\"status\":\"HW_UNAVAILABLE\"}";
            auto chal = extractULong(rpc, "challenge");
            auto match = sensor_->captureAuth();
            return trusty_->verifyAndSign(caller, match, chal);
        }
        if (rpc.find("\"op\":\"cancel\"") != std::string::npos) {
            sensor_->cancel();
            return "{\"status\":\"OK\"}";
        }
        return "{\"error\":\"UNKNOWN_OP\"}";
    }

private:
    static uint64_t extractULong(const std::string& json, const char* key) {
        auto pos = json.find(std::string("\"") + key + "\":");
        return pos == std::string::npos ? 0 : std::stoull(json.substr(pos + strlen(key) + 3));
    }

    std::unique_ptr<FingerprintSensor> sensor_;
    std::unique_ptr<TrustyClient>      trusty_;
};

}  // namespace personaphone

int main() {
    using personaphone::BiometricArbiter;
    BiometricArbiter a;
    a.serve([&](int c, const std::string& r) { return a.handleRpc(c, r); });
    return 0;
}
