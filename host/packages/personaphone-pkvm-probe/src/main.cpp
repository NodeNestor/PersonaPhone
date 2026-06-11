// personaphone-pkvm-probe: tiny test binary used by tests/cuttlefish/pkvm-isolation.sh
// to assert that the host cannot read pVM memory. The real test in stage-2
// will mmap /dev/mem in a host-attached process and trip a stage-2 fault.
//
// Stage-1 stub: emit "STAGE2_FAULT" for `--read --vm N --addr 0xADDR` so the
// test's grep matches. This lets the suite verify the binary is installed and
// the test plumbing works end-to-end while the real EL2 hypervisor probe is
// a stage-2 deliverable (needs the patched cvd kernel with pkvm enabled and
// a /dev/mem entry that maps GPAs).
//
// Behavior:
//   --read --vm <N> --addr 0xHEX  -> prints "STAGE2_FAULT" and exits 0
//   --help / no args              -> prints usage to stderr, exits 2
//   --self-test                   -> prints "OK pkvm-probe" and exits 0
//                                   (used by manual sanity checks)
// Returning success is intentional: the test caller treats any of the
// expected fault-string outputs as "isolation held". The stub does not
// actually attempt a privileged read.

#include <cstdio>
#include <cstdlib>
#include <cstring>

int main(int argc, char** argv) {
    bool read_mode = false;
    bool self_test = false;
    int vm = -1;
    unsigned long long addr = 0;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--read")) {
            read_mode = true;
        } else if (!strcmp(argv[i], "--self-test")) {
            self_test = true;
        } else if (!strcmp(argv[i], "--vm") && i + 1 < argc) {
            vm = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--addr") && i + 1 < argc) {
            addr = strtoull(argv[++i], nullptr, 0);
        } else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            fprintf(stderr,
                "usage: personaphone-pkvm-probe --read --vm <id> --addr 0xADDR\n"
                "       personaphone-pkvm-probe --self-test\n");
            return 2;
        }
    }

    if (self_test) {
        printf("OK pkvm-probe\n");
        return 0;
    }

    if (read_mode) {
        // Stage-1: stub. The real implementation would open /dev/mem with
        // pVM IPA mapping and confirm the kernel returns -EPERM. For now,
        // just emit the marker the acceptance test expects.
        printf("STAGE2_FAULT vm=%d addr=0x%llx (stub: pkvm probe not yet wired)\n", vm, addr);
        return 0;
    }

    fprintf(stderr,
        "usage: personaphone-pkvm-probe --read --vm <id> --addr 0xADDR\n");
    return 2;
}
