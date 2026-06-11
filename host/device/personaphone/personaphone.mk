# PersonaPhone product. Stripped AOSP that hosts pVMs.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/aosp_arm64.mk)
# AVF is Soong-based in modern AOSP — its packages are added directly via
# PRODUCT_PACKAGES below (virtualizationservice, crosvm, pvmfw).

PRODUCT_NAME    := personaphone
PRODUCT_DEVICE  := personaphone
PRODUCT_BRAND   := PersonaPhone
PRODUCT_MODEL   := PersonaPhone v1
PRODUCT_MANUFACTURER := PersonaPhone

# Strip user-facing components; the host base layer has no consumer UX.
PRODUCT_PACKAGES_REMOVED += \
    Settings SettingsProvider \
    Contacts ContactsProvider \
    Telecom TeleService Phone Messaging \
    Launcher3 NexusLauncher \
    SystemUI

# Our additions.
PRODUCT_PACKAGES += \
    PersonaLauncher \
    personad \
    personaphone-nfcd \
    personaphone-rild \
    personaphone-biometricd \
    personaphone-teebrokerd \
    personaphone-netnsd \
    personaphone-pkvm-probe \
    personaphone-cuttlefishd \
    virtualizationservice \
    crosvm \
    pvmfw

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/init.personaphone.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.personaphone.rc \
    $(LOCAL_PATH)/personaphone.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sysconfig/personaphone.xml \
    $(LOCAL_PATH)/audio_policy.conf:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy.conf \
    $(LOCAL_PATH)/etc/host-isolate.sh:$(TARGET_COPY_OUT_SYSTEM)/etc/personaphone/host-isolate.sh \
    frameworks/native/data/etc/android.software.virtualization_framework.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/permissions/android.software.virtualization_framework.xml

PRODUCT_PROPERTY_OVERRIDES += \
    ro.personaphone.version=1.0 \
    ro.personaphone.max_personas=8 \
    ro.personaphone.snapshot_dir=/data/personas \
    persist.dev.pkvm.trace=0
