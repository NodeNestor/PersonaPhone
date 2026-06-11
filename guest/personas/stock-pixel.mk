# Stock Pixel Android persona with Google Play.
$(call inherit-product, $(LOCAL_PATH)/../base.mk)
PRODUCT_NAME    := stock-pixel_personaphone
PRODUCT_DEVICE  := personaphone_guest
PRODUCT_BRAND   := PersonaPhone
PRODUCT_MODEL   := PersonaPhone Stock
PRODUCT_PACKAGES += \
    GooglePlayServices \
    GoogleServicesFramework \
    PrebuiltGmsCore
PRODUCT_PROPERTY_OVERRIDES += \
    ro.personaphone.persona.flavor=stock-pixel \
    ro.com.google.gmsversion=24.40.32
