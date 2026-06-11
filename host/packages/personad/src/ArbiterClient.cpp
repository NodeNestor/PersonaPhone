#include "ArbiterClient.h"
#include <android-base/logging.h>
// sys/socket.h must precede linux/vm_sockets.h (kernel uapi header uses
// sizeof(struct sockaddr) without forward-declaring it).
#include <sys/socket.h>
#include <linux/vm_sockets.h>
#include <unistd.h>
#include <cstring>

namespace personaphone {

ArbiterClient::ArbiterClient(std::string name, uint32_t port)
    : name_(std::move(name)), port_(port) {}

void ArbiterClient::send(const std::string& json) {
    int s = socket(AF_VSOCK, SOCK_STREAM, 0);
    if (s < 0) { PLOG(ERROR) << "vsock socket"; return; }
    sockaddr_vm a{};
    a.svm_family = AF_VSOCK;
    a.svm_cid    = VMADDR_CID_HOST;
    a.svm_port   = port_;
    if (connect(s, reinterpret_cast<sockaddr*>(&a), sizeof(a)) < 0) {
        PLOG(WARNING) << "vsock connect to " << name_;
        close(s); return;
    }
    auto out = json + "\n";
    ::send(s, out.data(), out.size(), 0);
    close(s);
}

void ArbiterClient::notifySwitchStarting(int outgoing, int incoming) {
    send("{\"op\":\"switch_starting\",\"outgoing\":" + std::to_string(outgoing) +
         ",\"incoming\":" + std::to_string(incoming) + "}");
}
void ArbiterClient::attach(int persona) {
    send("{\"op\":\"attach\",\"persona\":" + std::to_string(persona) + "}");
}
void ArbiterClient::detach(int persona) {
    send("{\"op\":\"detach\",\"persona\":" + std::to_string(persona) + "}");
}

}  // namespace personaphone
