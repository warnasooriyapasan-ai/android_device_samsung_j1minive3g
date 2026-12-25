# Release name
PRODUCT_RELEASE_NAME := j1minive3g

# Inherit from the common Open Source product configuration
$(call inherit-product, $(SRC_TARGET_DIR)/product/aosp_base_telephony.mk)

# Inherit from OmniROM common configuration (used by TWRP)
$(call inherit-product, vendor/omni/config/common.mk)

# Device identifier
PRODUCT_DEVICE := j1minive3g
PRODUCT_NAME := omni_j1minive3g
PRODUCT_BRAND := samsung
PRODUCT_MODEL := SM-J106H
PRODUCT_MANUFACTURER := samsung
