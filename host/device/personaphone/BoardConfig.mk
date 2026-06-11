TARGET_ARCH := arm64
TARGET_ARCH_VARIANT := armv9-a
TARGET_CPU_VARIANT := generic
TARGET_CPU_ABI  := arm64-v8a
TARGET_BOOTLOADER_BOARD_NAME := personaphone

BOARD_USES_GENERIC_AUDIO := false
BOARD_USES_PVMFW := true
BOARD_AVF_ENABLED := true
BOARD_AVF_GUEST_KERNEL_SUPPORTED := true
BOARD_AVF_HOST_NFC_PROXY := true
BOARD_AVF_HOST_RIL_PROXY := true
BOARD_AVF_HOST_BIOMETRIC_PROXY := true

# A/B partitions with virtual partitioning so OTA can fix snapshot dir.
AB_OTA_UPDATER := true
AB_OTA_PARTITIONS := boot init_boot vendor_boot system system_ext vendor product odm pvmfw
BOARD_USES_RECOVERY_AS_BOOT := true

BOARD_BOOTIMAGE_PARTITION_SIZE     := 268435456
BOARD_INIT_BOOT_IMAGE_PARTITION_SIZE := 134217728
BOARD_VENDOR_BOOT_IMAGE_PARTITION_SIZE := 134217728
BOARD_SYSTEMIMAGE_PARTITION_SIZE   := 4294967296
BOARD_VENDORIMAGE_FILE_SYSTEM_TYPE := f2fs
BOARD_USERDATAIMAGE_FILE_SYSTEM_TYPE := f2fs

BOARD_AVB_ENABLE := true
BOARD_AVB_ALGORITHM := SHA256_RSA4096
BOARD_AVB_KEY_PATH := $(LOCAL_PATH)/../../tools/signing/keys/avb.pem
BOARD_AVB_ROLLBACK_INDEX := 1

# pVM-friendly virtio host backends in DT.
BOARD_AVB_VBMETA_SYSTEM := system
BOARD_PERSONAPHONE_VIRTIO_BACKENDS := \
    virtio-vsock \
    virtio-gpu-gfxstream \
    virtio-input \
    virtio-net \
    virtio-blk \
    virtio-console \
    virtio-snd \
    virtio-balloon \
    virtio-rng

include device/google/zuma/BoardConfigBase.mk
