#pragma once
#include <string>
#include <unordered_map>
#include <mutex>

namespace personaphone {

// Per-persona data PDP multiplexer. Each persona may have its own PDP context
// up to the carrier's limit; if the carrier permits only one PDP, all data
// routes through the foreground persona.
class DataPdpMux {
public:
    std::string setup(int persona, const std::string& rpc);
    void teardown(int persona);

private:
    struct Pdp {
        int    cid;
        std::string apn;
        std::string ipv4;
        std::string ipv6;
    };
    std::mutex mu_;
    std::unordered_map<int, Pdp> pdps_;
    int nextCid_ = 1;
};

}  // namespace personaphone
