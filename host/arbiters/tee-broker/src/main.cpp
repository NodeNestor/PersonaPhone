// personaphone-teebrokerd: multi-tenant TEE broker.
//
// Wraps Keymint AIDL — each persona gets its own keyspace inside Trusty,
// namespaced by the SHA256 of the persona's DICE chain. The broker validates
// each request against the calling persona's DICE before passing through to
// the persona_broker Trusty trustlet.
//
// vsock port 5004.

#include "../../common/ArbiterCore.h"
#include "KeymintProxy.h"
#include "DiceValidator.h"
#include <android-base/logging.h>

namespace personaphone {

class TeeBroker : public ArbiterCore {
public:
    TeeBroker()
        : ArbiterCore("personaphone-teebrokerd", 5004,
                      {.foregroundOnly = false}),  // any persona may use its own keys
          km_(std::make_unique<KeymintProxy>()),
          dice_(std::make_unique<DiceValidator>()) {}

    std::string handleRpc(int caller, const std::string& rpc) {
        // Caller DICE chain is delivered in the hello frame and bound to the
        // session in ArbiterCore. Each request gets bound to the caller's
        // persona namespace before reaching keymint.
        if (!dice_->isBoundToPersona(caller))
            return "{\"error\":\"DICE_NOT_VALIDATED\"}";

        return km_->proxy(caller, rpc);
    }

private:
    std::unique_ptr<KeymintProxy>  km_;
    std::unique_ptr<DiceValidator> dice_;
};

}  // namespace personaphone

int main() {
    using personaphone::TeeBroker;
    TeeBroker b;
    b.serve([&](int c, const std::string& r) { return b.handleRpc(c, r); });
    return 0;
}
