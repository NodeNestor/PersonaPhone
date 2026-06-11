# Disposable "burner" persona. Minimal apps, snapshot reset every boot.
$(call inherit-product, $(LOCAL_PATH)/../base.mk)
PRODUCT_NAME    := burner_personaphone
PRODUCT_DEVICE  := personaphone_guest
PRODUCT_BRAND   := PersonaPhone
PRODUCT_MODEL   := PersonaPhone Burner
PRODUCT_PACKAGES += \
    Signal \
    Browser
PRODUCT_PROPERTY_OVERRIDES += \
    ro.personaphone.persona.flavor=burner \
    ro.personaphone.persona.reset_on_boot=1
