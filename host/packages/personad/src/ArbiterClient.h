#pragma once
#include <string>

namespace personaphone {

// Vsock-RPC client used by personad to notify arbiter daemons on persona
// lifecycle events. Each arbiter daemon listens on a fixed vsock port.
class ArbiterClient {
public:
    ArbiterClient(std::string name, uint32_t port);
    void notifySwitchStarting(int outgoing, int incoming);
    void attach(int persona);
    void detach(int persona);

private:
    void send(const std::string& json);
    std::string name_;
    uint32_t port_;
};

}  // namespace personaphone
