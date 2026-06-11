#include "DataPdpMux.h"
#include <android-base/logging.h>
#include <sstream>

namespace personaphone {

std::string DataPdpMux::setup(int persona, const std::string& rpc) {
    std::lock_guard<std::mutex> lk(mu_);
    auto& p = pdps_[persona];
    if (p.cid == 0) p.cid = nextCid_++;
    p.apn  = "internet";
    p.ipv4 = "10." + std::to_string(persona) + ".0.2";
    LOG(INFO) << "Data PDP persona=" << persona << " cid=" << p.cid << " ipv4=" << p.ipv4;
    std::ostringstream o;
    o << "{\"status\":\"OK\",\"cid\":" << p.cid
      << ",\"ipv4\":\"" << p.ipv4 << "\",\"apn\":\"" << p.apn << "\"}";
    return o.str();
}

void DataPdpMux::teardown(int persona) {
    std::lock_guard<std::mutex> lk(mu_);
    pdps_.erase(persona);
}

}  // namespace personaphone
