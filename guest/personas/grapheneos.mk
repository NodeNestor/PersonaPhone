# GrapheneOS-hardened persona.
$(call inherit-product, $(LOCAL_PATH)/../base.mk)
PRODUCT_NAME    := grapheneos_personaphone
PRODUCT_DEVICE  := personaphone_guest
PRODUCT_BRAND   := PersonaPhone
PRODUCT_MODEL   := PersonaPhone GrapheneOS
PRODUCT_PACKAGES_REMOVED += GoogleServicesFramework GooglePlayServices
PRODUCT_PROPERTY_OVERRIDES += \
    ro.personaphone.persona.flavor=grapheneos \
    persist.security.hardened_malloc=1 \
    ro.config.fdroid_repo=https://f-droid.org/repo
