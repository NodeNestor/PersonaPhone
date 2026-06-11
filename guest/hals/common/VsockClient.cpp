#include "VsockClient.h"
#include <android-base/logging.h>
#include <linux/vm_sockets.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>

namespace personaphone::guest {

VsockClient::VsockClient(uint32_t p) : port_(p) {}
VsockClient::~VsockClient() { if (fd_ >= 0) close(fd_); }

bool VsockClient::ensureConnected(int personaId, const std::string& dice) {
    std::lock_guard<std::mutex> lk(mu_);
    if (fd_ >= 0) return true;
    int s = socket(AF_VSOCK, SOCK_STREAM, 0);
    if (s < 0) { PLOG(ERROR) << "vsock socket"; return false; }
    sockaddr_vm a{};
    a.svm_family = AF_VSOCK;
    a.svm_cid    = VMADDR_CID_HOST;
    a.svm_port   = port_;
    if (connect(s, reinterpret_cast<sockaddr*>(&a), sizeof(a)) < 0) {
        PLOG(WARNING) << "vsock connect to host:" << port_;
        close(s); return false;
    }
    fd_ = s;
    std::string hello = "{\"op\":\"hello\",\"persona_id\":" + std::to_string(personaId) +
                        ",\"dice\":\"" + dice + "\"}\n";
    write(fd_, hello.data(), hello.size());
    char buf[256]; ssize_t n = read(fd_, buf, sizeof(buf));
    (void)n;
    return true;
}

std::string VsockClient::call(const std::string& json) {
    std::lock_guard<std::mutex> lk(mu_);
    if (fd_ < 0) return "{\"error\":\"NOT_CONNECTED\"}";
    auto msg = json + "\n";
    if (write(fd_, msg.data(), msg.size()) < 0) return "{\"error\":\"IO\"}";
    char buf[8192];
    ssize_t n = read(fd_, buf, sizeof(buf));
    if (n <= 0) return "{\"error\":\"IO\"}";
    return std::string(buf, n);
}

}  // namespace personaphone::guest
