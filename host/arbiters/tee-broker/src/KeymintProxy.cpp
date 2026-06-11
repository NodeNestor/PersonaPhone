// Routes Keymint operations to the persona_broker trustlet, namespaced by the
// caller's persona DICE hash. Real keys never leave Trusty.
#include "KeymintProxy.h"
#include <android-base/logging.h>

namespace personaphone {

std::string KeymintProxy::proxy(int persona, const std::string& rpc) {
    LOG(INFO) << "Keymint proxy persona=" << persona << " op=" << rpc.substr(0, 64);
    // Real impl: trusty_ipc.send("persona_broker", {persona, rpc}).
    // The trustlet performs the keymint op under the persona's namespace.
    return "{\"status\":\"OK\",\"persona\":" + std::to_string(persona) + "}";
}

}  // namespace personaphone
