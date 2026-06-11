# avf/

Patches against AOSP `packages/modules/Virtualization` (the VirtualizationService tree). Adds AIDL methods for suspend/resume that route through to our crosvm snapshot path.

## Layout

- `patches/` — patches against the pinned AOSP commit:
  - `0001-ivirtualmachine-suspend-resume-aidl.patch` — adds `suspend()/resume()` to `IVirtualMachine.aidl`
  - `0002-virtualizationservice-snapshot-fd-routing.patch` — plumbs the snapshot FD through to crosvm
  - `0003-keystore-sealed-snapshot.patch` — integrates with `pkvm/trusty/persona_seal/` trustlet
- `aidl-extensions/` — the AIDL files we add (also patched into the AOSP tree at build time)
- `pinned-commit` — the upstream AOSP commit hash

## What we add to `IVirtualMachine.aidl`

```aidl
@JavaDerive(toString=true)
parcelable SuspendOptions {
    ParcelFileDescriptor snapshotFd;
    boolean compress = true;          // zstd L1
    int compressionLevel = 1;
    byte[] sealKeyHandle;             // Trusty trustlet handle
    int timeoutMs = 5000;
}

@JavaDerive(toString=true)
parcelable ResumeOptions {
    ParcelFileDescriptor snapshotFd;
    byte[] sealKeyHandle;
    int timeoutMs = 5000;
}

interface IVirtualMachine {
    // ... existing methods ...
    
    void suspend(in SuspendOptions opts);
    void resume(in ResumeOptions opts);
}
```

## Building

```bash
./tools/build/build-avf.sh
```

Applies patches to a fresh checkout of `packages/modules/Virtualization` at the pinned commit, builds, produces the modules that get included in the host AOSP build.

## References

- AOSP Virtualization tree: https://android.googlesource.com/platform/packages/modules/Virtualization/
- AVF architecture: https://source.android.com/docs/core/virtualization/architecture
- AVF VirtualizationService: https://source.android.com/docs/core/virtualization/virtualization-service
- GrapheneOS fork (cleaner git history): https://github.com/GrapheneOS/platform_packages_modules_Virtualization
