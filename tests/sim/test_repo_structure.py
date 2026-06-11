"""Structural / contract tests on the repository itself.

These catch drift: if PLAN.md says a path must exist, this test asserts it
does. If a referenced upstream pin isn't valid JSON, we catch it here.
"""
import json
import pathlib
import pytest

ROOT = pathlib.Path(__file__).resolve().parents[2]


REQUIRED_PATHS = [
    "PLAN.md",
    "README.md",
    "LICENSE",
    "docs/architecture.md",
    "docs/dev-loop.md",
    "docs/runbook.md",
    "docs/threat-model.md",
    "docs/references.md",
    "tools/build/setup-host.sh",
    "tools/build/sync-sources.sh",
    "tools/build/build-all.sh",
    "tools/build/build-kernel.sh",
    "tools/build/build-crosvm.sh",
    "tools/build/cuttlefish-up.sh",
    "tools/build/pins.json",
    "tools/signing/generate-keys.sh",
    "tools/signing/sign-all.sh",
    "tools/flash/flash-pixel.sh",
    "tools/test/run.sh",
    "tools/test/fake-nfc/fake_nfc.py",
    "tools/test/fake-biometric/fake_biometric.py",
    "tools/test/fake-trusty/fake_trusty.py",
    "host/device/personaphone/personaphone.mk",
    "host/device/personaphone/BoardConfig.mk",
    "host/device/personaphone/AndroidProducts.mk",
    "host/device/personaphone/init.personaphone.rc",
    "host/packages/personad/Android.bp",
    "host/packages/personad/aidl/com/personaphone/IPersonaService.aidl",
    "host/packages/personad/aidl/com/personaphone/PersonaConfig.aidl",
    "host/packages/personad/aidl/com/personaphone/PersonaStatus.aidl",
    "host/packages/personad/aidl/com/personaphone/IPersonaObserver.aidl",
    "host/packages/personad/src/PersonaStateMachine.h",
    "host/packages/personad/src/PersonaStateMachine.cpp",
    "host/packages/personad/src/PersonaService.h",
    "host/packages/personad/src/PersonaService.cpp",
    "host/packages/personad/src/main.cpp",
    "host/packages/PersonaLauncher/Android.bp",
    "host/packages/PersonaLauncher/AndroidManifest.xml",
    "host/arbiters/common/ArbiterCore.h",
    "host/arbiters/common/ArbiterCore.cpp",
    "host/arbiters/nfc/src/main.cpp",
    "host/arbiters/ril/src/main.cpp",
    "host/arbiters/biometric/src/main.cpp",
    "host/arbiters/tee-broker/src/main.cpp",
    "host/arbiters/netns/src/main.cpp",
    "guest/kernel-config/personaphone-guest.config",
    "guest/personas/grapheneos.mk",
    "guest/personas/stock-pixel.mk",
    "guest/personas/burner.mk",
    "guest/base.mk",
    "guest/hals/common/VsockClient.h",
    "guest/hals/nfc/src/Nfc.cpp",
    "guest/hals/ril/src/RadioService.cpp",
    "guest/hals/biometric/src/Fingerprint.cpp",
    "guest/hals/keymint/src/Keymint.cpp",
    "guest/hals/sensors/src/Sensors.cpp",
    "guest/hals/gnss/src/Gnss.cpp",
    "guest/hals/light/src/Lights.cpp",
    "guest/hals/vibrator/src/Vibrator.cpp",
    "guest/hals/camera/src/CameraProvider.cpp",
    "pkvm/personaphone.config",
    "pkvm/0001-pkvm-fast-stage2-invalidate.patch",
    "pkvm/trusty/persona_seal/main.c",
    "pkvm/trusty/persona_seal/seal.c",
    "pkvm/trusty/persona_broker/main.c",
    "crosvm/patches/0001-suspendable-virtio-gpu-arm64.patch",
    "crosvm/src/personaphone/snapshot.rs",
    "crosvm/src/personaphone/sealed.rs",
    "crosvm/src/personaphone/reflink.rs",
    "avf/aidl/android/system/virtualizationservice/SuspendOptions.aidl",
    "avf/aidl/android/system/virtualizationservice/ResumeOptions.aidl",
    "networking/apply-egress.sh",
    "networking/nftables/persona.template.nft",
    "networking/nftables/apply.sh",
    "networking/schema/persona-egress.schema.json",
    "ci/github/workflows/lint-and-unit.yml",
    "ci/github/workflows/cuttlefish.yml",
    "ci/github/workflows/release.yml",
    "ci/github/workflows/nightly.yml",
    "ci/drone/.drone.yml",
    "ci/docker/build-env.Dockerfile",
]


@pytest.mark.parametrize("path", REQUIRED_PATHS)
def test_required_path_exists(path):
    p = ROOT / path
    assert p.exists(), f"missing file: {p}"


def test_pins_json_is_valid_and_complete():
    pins = json.loads((ROOT / "tools/build/pins.json").read_text())
    # Required pin keys per setup-host.sh / sync-sources.sh.
    required = {"avbroot", "custota", "crosvm_upstream", "nfcgate", "wg_netns",
                "syzkaller", "pkvm_tester", "android_kvm_kernel", "aosp"}
    assert required <= set(pins.keys()) - {"_comment"}
    # Each pin has url + (ref or branch).
    for k, v in pins.items():
        if k.startswith("_"): continue
        assert "url" in v, k
        assert ("ref" in v) or ("branch" in v), k


def test_aidl_files_are_well_formed():
    """Light structural check on every .aidl: must declare a package and have
    either an interface or parcelable."""
    import re
    for aidl in (ROOT).rglob("*.aidl"):
        text = aidl.read_text()
        assert re.search(r"^package\s+[\w.]+;", text, re.M), f"no package in {aidl}"
        assert re.search(r"\b(interface|parcelable|enum)\b", text), f"empty .aidl {aidl}"


def test_all_shell_scripts_have_shebang():
    for sh in (ROOT/"tools").rglob("*.sh"):
        first = sh.read_text(errors="ignore").splitlines()[:1]
        assert first and first[0].startswith("#!"), f"missing shebang: {sh}"


def test_all_python_files_compile():
    import compileall
    ok = compileall.compile_dir(str(ROOT / "tests" / "sim"), quiet=1)
    assert ok == 1, "syntax errors in tests/sim/"
    ok = compileall.compile_dir(str(ROOT / "tools" / "test"), quiet=1)
    assert ok == 1, "syntax errors in tools/test/"


def test_aidl_methods_match_personad_state_machine():
    """The IPersonaService AIDL should reference all lifecycle entry points."""
    aidl = (ROOT/"host/packages/personad/aidl/com/personaphone/IPersonaService.aidl").read_text()
    for m in ("createPersona", "startPersona", "suspendPersona",
              "resumePersona", "destroyPersona", "switchToPersona",
              "getStatus", "listPersonas",
              "registerObserver", "unregisterObserver"):
        assert m in aidl, f"AIDL missing method: {m}"
