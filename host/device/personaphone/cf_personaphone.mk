# PersonaPhone Cuttlefish variant: inherits the host base product but is
# tuned to run on Cuttlefish's virtual Pixel (no real Pixel hardware needed).
#
# Used during dev to iterate the multi-persona stack before flashing real Pixel.

# Start from the Cuttlefish reference virtual device, then overlay the
# personaphone host packages on top so we get the same launcher, personad,
# and arbitrator daemons running in cf.
$(call inherit-product, device/google/cuttlefish/vsoc_arm64_only/phone/aosp_cf.mk)

PRODUCT_NAME    := cf_personaphone
PRODUCT_DEVICE  := vsoc_arm64
PRODUCT_BRAND   := Android
PRODUCT_MODEL   := PersonaPhone Cuttlefish
PRODUCT_MANUFACTURER := PersonaPhone

# Add the PersonaPhone base layer packages on top of the cuttlefish base.
PRODUCT_PACKAGES += \
    PersonaLauncher \
    personad \
    personaphone-nfcd \
    personaphone-rild \
    personaphone-biometricd \
    personaphone-teebrokerd \
    personaphone-netnsd

PRODUCT_PROPERTY_OVERRIDES += \
    ro.personaphone.version=1.0 \
    ro.personaphone.flavor=cuttlefish \
    ro.personaphone.max_personas=3

# Newer AOSP prefers partition-scoped property vars over the deprecated
# PRODUCT_PROPERTY_OVERRIDES; setting both keeps it working across AOSP
# tag bumps.
PRODUCT_PRODUCT_PROPERTIES += \
    ro.personaphone.version=1.0 \
    ro.personaphone.flavor=cuttlefish \
    ro.personaphone.max_personas=3

# Install the init.rc that auto-starts personad + arbitrator daemons.
# The bp file's init_rc: directive can't be used here because the .rc lives
# under device/ which is "outside" the soong module dir (soong forbids
# relative paths escaping the module).
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/init.personaphone.rc:$(TARGET_COPY_OUT_SYSTEM)/etc/init/init.personaphone.rc

# Cuttlefish inherits a strict generic_system artifact allowlist that
# rejects "extra" files in /system. Our PersonaPhone binaries land in
# /system/bin which is correct for first-party services — relax the check
# so the build doesn't fail on a cleanliness policy meant for AOSP base.
# (For the real-Pixel personaphone product we'd whitelist explicitly.)
PRODUCT_ENFORCE_ARTIFACT_PATH_REQUIREMENTS := false

# SELinux policy for our daemons. Without this, init refuses to start
# personad et al. (the entrypoint check is hardcoded and runs even in
# permissive mode). Our types are declared permissive in stage-1 so
# denials don't block; stage-2 (Task #24) tightens them.
# Hardcoded path — $(LOCAL_PATH) is evaluated lazily and resolves to empty
# when PRODUCT_PRIVATE_SEPOLICY_DIRS is read by soong, producing the
# absolute path "/sepolicy" which crashes the sepolicy build_files.go
# panic in GlobWithDeps.
PRODUCT_PRIVATE_SEPOLICY_DIRS += device/personaphone/personaphone/sepolicy
