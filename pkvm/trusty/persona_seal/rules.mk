LOCAL_DIR := $(GET_LOCAL_DIR)

MODULE := $(LOCAL_DIR)
MANIFEST := $(LOCAL_DIR)/manifest.json

MODULE_SRCS += \
    $(LOCAL_DIR)/main.c \
    $(LOCAL_DIR)/seal.c \
    $(LOCAL_DIR)/dice.c

MODULE_LIBRARY_DEPS += \
    trusty/user/base/lib/tipc \
    trusty/user/base/lib/keymaster \
    trusty/user/base/lib/dice \
    trusty/user/base/lib/openssl-stubs

include make/trusted_app.mk
