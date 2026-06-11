#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace personaphone {

class PN553 {
public:
    explicit PN553(std::string devPath);
    ~PN553();
    void init();
    void deinit();
    std::vector<uint8_t> send(const std::vector<uint8_t>& nciPacket);

private:
    std::string path_;
    int fd_ = -1;
};

}  // namespace personaphone
