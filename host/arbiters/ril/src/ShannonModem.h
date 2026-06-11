#pragma once
#include <string>

namespace personaphone {

class ShannonModem {
public:
    explicit ShannonModem(std::string devPath);
    std::string execute(const std::string& rpc);
    std::string signalStrength();

private:
    std::string path_;
    int fd_ = -1;
};

}  // namespace personaphone
