#include "FingerprintSensor.h"
#include <android-base/logging.h>
#include <fcntl.h>
#include <unistd.h>

namespace personaphone {

FingerprintSensor::FingerprintSensor(std::string p) : path_(std::move(p)) {
    fd_ = open(path_.c_str(), O_RDWR);
    if (fd_ < 0) PLOG(WARNING) << "open " << path_ << " (stub mode)";
}

std::vector<uint8_t> FingerprintSensor::captureEnrollment() {
    if (fd_ < 0) return {0xDE,0xAD,0xBE,0xEF};  // stub
    uint8_t cmd[] = {0x01};
    write(fd_, cmd, 1);
    uint8_t buf[1024]; ssize_t n = read(fd_, buf, sizeof(buf));
    return std::vector<uint8_t>(buf, buf + std::max<ssize_t>(0, n));
}

std::vector<uint8_t> FingerprintSensor::captureAuth() {
    if (fd_ < 0) return {0xDE,0xAD,0xBE,0xEF};
    uint8_t cmd[] = {0x02};
    write(fd_, cmd, 1);
    uint8_t buf[1024]; ssize_t n = read(fd_, buf, sizeof(buf));
    return std::vector<uint8_t>(buf, buf + std::max<ssize_t>(0, n));
}

void FingerprintSensor::cancel() {
    if (fd_ < 0) return;
    uint8_t cmd[] = {0x00};
    write(fd_, cmd, 1);
}

}  // namespace personaphone
