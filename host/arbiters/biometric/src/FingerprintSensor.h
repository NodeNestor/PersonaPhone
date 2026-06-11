#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace personaphone {

class FingerprintSensor {
public:
    explicit FingerprintSensor(std::string devPath);
    std::vector<uint8_t> captureEnrollment();
    std::vector<uint8_t> captureAuth();
    void cancel();

private:
    std::string path_;
    int fd_ = -1;
};

}  // namespace personaphone
