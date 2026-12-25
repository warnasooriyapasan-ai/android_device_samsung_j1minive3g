# Release name
PRODUCT_RELEASE_NAME := j1minive3g

# Inherit LineageOS common phone configuration
$(call inherit-product, vendor/cm/config/common_full_phone.mk)

# Inherit device configuration
$(call inherit-product, device/samsung/j1minive3g/device_j1minive3g.mk)

# Device identifier
PRODUCT_DEVICE := j1minive3g
PRODUCT_NAME := lineage_j1minive3g
PRODUCT_BRAND := samsung
PRODUCT_MODEL := SM-J106H
PRODUCT_MANUFACTURER := samsung
