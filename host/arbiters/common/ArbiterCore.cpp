#include "ArbiterCore.h"
#include <android-base/logging.h>
// sys/socket.h MUST precede linux/vm_sockets.h — the kernel uapi header
// uses sizeof(struct sockaddr) without forward-declaring it.
#include <sys/socket.h>
#include <linux/vm_sockets.h>
#include <unistd.h>
#include <thread>
#include <cstring>

namespace personaphone {

ArbiterCore::ArbiterCore(std::string n, uint32_t p, ArbiterPolicy pol)
    : name_(std::move(n)), port_(p), policy_(pol) {}

ArbiterCore::~ArbiterCore() { running_ = false; }

void ArbiterCore::setForeground(int persona) { fg_.store(persona); }

void ArbiterCore::registerPersona(int p) {
    std::lock_guard<std::mutex> lk(mu_); registered_.insert(p);
}
void ArbiterCore::unregisterPersona(int p) {
    std::lock_guard<std::mutex> lk(mu_); registered_.erase(p);
}
bool ArbiterCore::isRegistered(int p) {
    std::lock_guard<std::mutex> lk(mu_); return registered_.count(p) > 0;
}

void ArbiterCore::serve(RpcHandler handler) {
    int s = socket(AF_VSOCK, SOCK_STREAM, 0);
    if (s < 0) { PLOG(FATAL) << name_ << " vsock socket"; }

    sockaddr_vm a{};
    a.svm_family = AF_VSOCK;
    a.svm_cid    = VMADDR_CID_ANY;
    a.svm_port   = port_;

    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof(a)) < 0)
        PLOG(FATAL) << name_ << " bind vsock:" << port_;
    if (listen(s, 16) < 0)
        PLOG(FATAL) << name_ << " listen";

    LOG(INFO) << name_ << " listening on vsock port " << port_;

    while (running_.load()) {
        sockaddr_vm peer{};
        socklen_t plen = sizeof(peer);
        int c = accept(s, reinterpret_cast<sockaddr*>(&peer), &plen);
        if (c < 0) continue;
        std::thread([this, c, handler]() {
            // First line: hello with persona_id + DICE attestation.
            // Subsequent lines: RPCs.
            char buf[8192];
            std::string line;
            int callerPersona = -1;
            while (running_.load()) {
                ssize_t n = read(c, buf, sizeof(buf));
                if (n <= 0) break;
                line.append(buf, n);
                size_t nl;
                while ((nl = line.find('\n')) != std::string::npos) {
                    auto msg = line.substr(0, nl);
                    line.erase(0, nl + 1);

                    if (callerPersona < 0) {
                        // Expect: {"op":"hello","persona_id":N,"dice":"..."}
                        auto pos = msg.find("\"persona_id\":");
                        if (pos != std::string::npos)
                            callerPersona = std::stoi(msg.substr(pos + 13));
                        registerPersona(callerPersona);
                        std::string ack = "{\"status\":\"OK\"}\n";
                        write(c, ack.data(), ack.size());
                        continue;
                    }

                    if (policy_.foregroundOnly && !isForeground(callerPersona)) {
                        std::string err = "{\"error\":\"NOT_FOREGROUND\"}\n";
                        write(c, err.data(), err.size());
                        continue;
                    }
                    std::string out = handler(callerPersona, msg) + "\n";
                    write(c, out.data(), out.size());
                }
            }
            unregisterPersona(callerPersona);
            close(c);
        }).detach();
    }
    close(s);
}

void ArbiterCore::handleControl(const std::string& json) {
    // Cheap parser: switch_starting / attach / detach
    auto getInt = [&](const char* key) -> int {
        auto pos = json.find(std::string("\"") + key + "\":");
        return pos == std::string::npos ? -1 : std::stoi(json.substr(pos + strlen(key) + 3));
    };
    if (json.find("\"op\":\"attach\"") != std::string::npos) {
        setForeground(getInt("persona"));
    } else if (json.find("\"op\":\"detach\"") != std::string::npos) {
        int p = getInt("persona");
        if (foreground() == p) setForeground(-1);
    } else if (json.find("\"op\":\"switch_starting\"") != std::string::npos) {
        // Grace period handled by personad; just log here.
        LOG(INFO) << name_ << " switch_starting incoming="
                  << getInt("incoming") << " outgoing=" << getInt("outgoing");
    }
}

}  // namespace personaphone
