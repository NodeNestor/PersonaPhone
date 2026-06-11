#!/usr/bin/env bash
# Final pre-flash gate. Runs every check that can be done without a device,
# in order of increasing cost. If anything fails, the firstflash.sh refuses
# to proceed to hardware.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

banner() { printf '\n\e[1;36m== %s ==\e[0m\n' "$*"; }

banner "1. Repo structure + AIDL syntax"
python3 -m pytest "$ROOT/tests/sim/test_repo_structure.py" -q

banner "2. Persona FSM (Python mirror of C++)"
python3 -m pytest "$ROOT/tests/sim/test_fsm.py" -q

banner "3. Persona FSM (C++ direct)"
bash "$ROOT/tests/unit/run-cpp-unit.sh"

banner "4. Snapshot file format + encryption"
python3 -m pytest "$ROOT/tests/sim/test_snapshot_format.py" -q

banner "5. Arbiter routing"
python3 -m pytest "$ROOT/tests/sim/test_arbiter_routing.py" -q

banner "6. Netns + nftables config"
python3 -m pytest "$ROOT/tests/sim/test_netns_config.py" -q

banner "7. End-to-end orchestration"
python3 -m pytest "$ROOT/tests/sim/test_personad_orchestration.py" -q

banner "8. DICE binding"
python3 -m pytest "$ROOT/tests/sim/test_dice_binding.py" -q

banner "9. Fake peripherals (TCP loopback)"
python3 -m pytest "$ROOT/tests/sim/test_fake_servers.py" -q

banner "10. Rust crosvm snapshot module"
bash "$ROOT/tests/unit/run-rust-skel.sh" >/dev/null

banner "11. Shellcheck (errors-only)"
bash "$ROOT/tests/sim/run_shellcheck.sh"

banner "12. Live multi-persona demo (3 personas, 4 arbiters, 53 switches)"
python3 "$ROOT/tools/demo/live-demo.py" >/dev/null && echo "  demo OK"

banner "ALL GATES PASS"
