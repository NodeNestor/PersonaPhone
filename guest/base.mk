# Base guest pVM Android product. Personas inherit from this.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/aosp_arm64.mk)

PRODUCT_PACKAGES += \
    android.hardware.nfc-service.personaphone-virt \
    android.hardware.radio-service.personaphone-virt \
    android.hardware.biometrics.fingerprint-service.personaphone-virt \
    android.hardware.biometrics.face-service.personaphone-virt \
    android.hardware.keymint-service.personaphone-virt \
    android.hardware.gnss-service.personaphone-virt \
    android.hardware.sensors-service.personaphone-virt \
    android.hardware.audio-service.personaphone-virt \
    android.hardware.light-service.personaphone-virt \
    android.hardware.vibrator-service.personaphone-virt

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/system/init.guest.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.guest.rc \
    frameworks/native/data/etc/android.hardware.virtual_machine.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.virtual_machine.xml

# Snapshot-friendly tunings: drop boot animation, tune doze.
PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.bootanim=false \
    ro.bootanim.set_orientation_logo_mask=0 \
    persist.power.doze.adaptive=1 \
    ro.power.aggressive_idle_threshold_ms=30000
