#pragma once
#include <string>
#include <unordered_map>
#include <mutex>

namespace personaphone {

// On hello from a pVM, the caller sends its DICE chain. We validate the chain
// against pvmfw's measurement and bind {persona_id → dice_sha256} for the
// lifetime of the connection.
class DiceValidator {
public:
    bool validateAndBind(int persona, const std::string& diceChain);
    bool isBoundToPersona(int persona);
    std::string diceFor(int persona);

private:
    std::mutex mu_;
    std::unordered_map<int, std::string> bound_;
};

}  // namespace personaphone
