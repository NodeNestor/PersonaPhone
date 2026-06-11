// personaphone-netnsd: per-persona network namespace controller.
//
// Run under CAP_NET_ADMIN. Receives commands from personad over a Unix socket
// and configures: tap device, netns, dnsmasq, wireguard/tor egress, nftables
// rules.
//
// See networking/ for the templates and shell helpers it invokes.

#include <android-base/logging.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

void run(const std::string& cmd) {
    LOG(INFO) << "$ " << cmd;
    int rc = system(cmd.c_str());
    if (rc != 0) LOG(ERROR) << "non-zero exit " << rc << " for: " << cmd;
}

void createPersonaNetns(int id, const std::string& egressJson) {
    std::string ns = "persona_" + std::to_string(id);
    run("ip netns add " + ns + " || true");
    run("ip tuntap add tap_" + ns + " mode tap || true");
    run("ip link set tap_" + ns + " netns " + ns);
    run("ip netns exec " + ns + " ip link set lo up");
    run("ip netns exec " + ns + " ip addr add 10." + std::to_string(id) + ".0.2/24 dev tap_" + ns);
    run("ip netns exec " + ns + " ip link set tap_" + ns + " up");

    // Apply egress config.
    setenv("EGRESS_JSON", egressJson.c_str(), 1);
    setenv("PERSONA_ID", std::to_string(id).c_str(), 1);
    run("/system/etc/personaphone/networking/apply-egress.sh");
}

void destroyPersonaNetns(int id) {
    std::string ns = "persona_" + std::to_string(id);
    run("ip netns delete " + ns + " || true");
    run("ip link delete tap_" + ns + " || true");
}

void serve() {
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un a{}; a.sun_family = AF_UNIX;
    strncpy(a.sun_path, "/dev/socket/netnsd", sizeof(a.sun_path) - 1);
    unlink(a.sun_path);
    bind(s, (sockaddr*)&a, sizeof(a)); listen(s, 8);
    LOG(INFO) << "netnsd listening on /dev/socket/netnsd";
    while (true) {
        int c = accept(s, nullptr, nullptr);
        char buf[8192]; ssize_t n = read(c, buf, sizeof(buf));
        if (n > 0) {
            std::string msg(buf, n);
            if (msg.rfind("CREATE ", 0) == 0) {
                int id; char egress[4096];
                sscanf(msg.c_str(), "CREATE %d %4095[^\n]", &id, egress);
                createPersonaNetns(id, egress);
                std::string ok = "OK\n"; write(c, ok.data(), ok.size());
            } else if (msg.rfind("DESTROY ", 0) == 0) {
                int id; sscanf(msg.c_str(), "DESTROY %d", &id);
                destroyPersonaNetns(id);
                std::string ok = "OK\n"; write(c, ok.data(), ok.size());
            }
        }
        close(c);
    }
}

}  // namespace

int main() {
    android::base::InitLogging(nullptr);
    serve();
    return 0;
}
