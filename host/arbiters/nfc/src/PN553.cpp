// NXP PN553 driver shim. Talks to /dev/nq-nci which exposes the NCI byte
// stream after the NXP kernel driver. Pattern lifted from AOSP
// external/libnfc-nci's halimpl_pn553.cc + nfcgate's libnfc-nci fork.

#include "PN553.h"
#include <android-base/logging.h>
#include <fcntl.h>
#include <unistd.h>

namespace personaphone {

PN553::PN553(std::string p) : path_(std::move(p)) {
    fd_ = open(path_.c_str(), O_RDWR | O_NONBLOCK);
    if (fd_ < 0) PLOG(ERROR) << "open " << path_;
}
PN553::~PN553() { if (fd_ >= 0) close(fd_); }

void PN553::init() {
    if (fd_ < 0) return;
    // CORE_RESET (idle=0)
    uint8_t reset[] = {0x20, 0x00, 0x01, 0x00};
    write(fd_, reset, sizeof(reset));
    // CORE_INIT
    uint8_t init[] = {0x20, 0x01, 0x00};
    write(fd_, init, sizeof(init));
}

void PN553::deinit() {
    if (fd_ < 0) return;
    uint8_t reset[] = {0x20, 0x00, 0x01, 0x01};  // idle=1
    write(fd_, reset, sizeof(reset));
}

std::vector<uint8_t> PN553::send(const std::vector<uint8_t>& pkt) {
    if (fd_ < 0) return {};
    write(fd_, pkt.data(), pkt.size());
    uint8_t buf[512];
    ssize_t n = read(fd_, buf, sizeof(buf));
    if (n <= 0) return {};
    return {buf, buf + n};
}

}  // namespace personaphone
