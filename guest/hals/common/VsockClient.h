// Shared vsock client used by every virt HAL. Connects to host CID
// VMADDR_CID_HOST on a per-arbiter port. After connect we send a hello
// frame: {"op":"hello","persona_id":N,"dice":"..."} then exchange
// line-delimited JSON RPCs.
#pragma once
#include <cstdint>
#include <mutex>
#include <string>

namespace personaphone::guest {

class VsockClient {
public:
    explicit VsockClient(uint32_t hostPort);
    ~VsockClient();

    /** Lazily connect + handshake; returns false if not available. */
    bool ensureConnected(int personaId, const std::string& diceChain);

    /** Send one RPC, wait for one line of response. Thread-safe. */
    std::string call(const std::string& json);

private:
    uint32_t port_;
    int fd_ = -1;
    std::mutex mu_;
};

}  // namespace personaphone::guest
