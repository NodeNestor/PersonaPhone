#pragma once
#include <string>
#include <aidl/com/personaphone/PersonaConfig.h>

namespace personaphone {

class VmController {
public:
    void coldStart(int id, const aidl::com::personaphone::PersonaConfig& cfg);
    void snapshot(int id, const std::string& path, bool encrypted);
    void restore(int id, const std::string& path);
    void destroy(int id);
};

}  // namespace personaphone
