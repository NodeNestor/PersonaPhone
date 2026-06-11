#pragma once
#include <string>

namespace personaphone {

class KeymintProxy {
public:
    std::string proxy(int callerPersona, const std::string& rpc);
};

}  // namespace personaphone
