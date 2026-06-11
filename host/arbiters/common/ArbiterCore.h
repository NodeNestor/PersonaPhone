// Shared scaffolding for all arbiter daemons: vsock server, foreground
// tracking, observer hookup. Each peripheral specialises ::routeRpc().
#pragma once
#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>

namespace personaphone {

struct ArbiterPolicy {
    /** If true, only the foreground persona may issue commands;
        background returns NOT_FOREGROUND. */
    bool foregroundOnly = true;

    /** If true, on switch_starting we send a GRACE_PERIOD packet to the
        outgoing persona before detaching. */
    bool sendGracePeriod = true;

    /** Grace window in milliseconds. */
    int gracePeriodMs = 200;
};

class ArbiterCore {
public:
    using RpcHandler = std::function<std::string(int callerPersona, const std::string& rpc)>;

    ArbiterCore(std::string daemonName, uint32_t vsockPort, ArbiterPolicy policy);
    virtual ~ArbiterCore();

    /** Bind and serve. Blocking. */
    void serve(RpcHandler handler);

    /** Set the current foreground persona id (-1 = none). Thread-safe. */
    void setForeground(int persona);
    int  foreground() const { return fg_.load(); }

    bool isForeground(int persona) const { return persona == fg_.load(); }

    /** For tests: register a persona id as "attached" (its HAL has connected). */
    void registerPersona(int persona);
    void unregisterPersona(int persona);
    bool isRegistered(int persona);

protected:
    void handleControl(const std::string& json);

private:
    std::string name_;
    uint32_t port_;
    ArbiterPolicy policy_;
    std::atomic<int> fg_{-1};
    std::mutex mu_;
    std::unordered_set<int> registered_;
    std::atomic<bool> running_{true};
};

}  // namespace personaphone
