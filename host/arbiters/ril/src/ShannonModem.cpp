// Shannon modem driver shim. Talks to the cpif kernel driver via
// /dev/umts_router (the IPC channel used by Samsung Shannon modem on Pixel).
#include "ShannonModem.h"
#include <android-base/logging.h>
#include <fcntl.h>
#include <unistd.h>

namespace personaphone {

ShannonModem::ShannonModem(std::string p) : path_(std::move(p)) {
    fd_ = open(path_.c_str(), O_RDWR | O_NONBLOCK);
    if (fd_ < 0) PLOG(WARNING) << "open " << path_ << " (will run in stub mode)";
}

std::string ShannonModem::execute(const std::string& rpc) {
    if (fd_ < 0) return "{\"status\":\"STUB_OK\"}";
    write(fd_, rpc.data(), rpc.size());
    char buf[1024]; ssize_t n = read(fd_, buf, sizeof(buf));
    if (n <= 0) return "{\"error\":\"NO_REPLY\"}";
    return std::string(buf, n);
}

std::string ShannonModem::signalStrength() {
    if (fd_ < 0) return "{\"status\":\"OK\",\"rssi\":-72,\"rsrp\":-95,\"rsrq\":-9}";
    write(fd_, "{\"op\":\"signal_strength\"}", 25);
    char buf[256]; ssize_t n = read(fd_, buf, sizeof(buf));
    if (n <= 0) return "{}";
    return std::string(buf, n);
}

}  // namespace personaphone
