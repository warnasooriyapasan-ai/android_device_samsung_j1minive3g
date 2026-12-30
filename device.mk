LOCAL_PATH := device/samsung/j1minive3g

$(call inherit-product, $(SRC_TARGET_DIR)/product/languages_full.mk)
$(call inherit-product, device/common/gps/gps_eu_supl.mk)

# Proprietary blobs extracted directly from stock SM-J106H (J106HDDS0AQH1)
$(call inherit-product-if-exists, vendor/samsung/j1minive3g/j1minive3g-vendor.mk)

# Overlays
PRODUCT_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

# Dalvik heap config (1 GB RAM, HDPI 240 dpi)
PRODUCT_TAGS += dalvik.gc.type-precise
$(call inherit-product, frameworks/native/build/phone-hdpi-512-dalvik-heap.mk)

PRODUCT_AAPT_CONFIG := normal hdpi
PRODUCT_AAPT_PREF_CONFIG := hdpi

# ART properties
PRODUCT_PROPERTY_OVERRIDES += \
	ro.sys.fw.dex2oat_thread_count=4 \
	dalvik.vm.dex2oat-flags=--no-watch-dog \
	camera.disable_zsl_mode=1 \
	ro.sdcardfs.enable=true \
	wifi.interface=wlan0

# Ramdisk rootdir (verified stock SM-J106H scripts)
PRODUCT_PACKAGES += \
	fstab.sc8830 \
	init.board.rc \
	init.gps.rc \
	init.j1minive3g.rc \
	init.j1minive3g_base.rc \
	init.rilcommon.rc \
	init.sc8830.rc \
	init.sc8830.usb.rc \
	init.sc8830_ss.rc \
	init.wifi.rc \
	ueventd.sc8830.rc

# Hardware keylayouts (Home=172 on sci-keypad, Back=158 & Recents=254 on sec_touchscreen)
PRODUCT_COPY_FILES += \
	$(LOCAL_PATH)/keylayout/sci-keypad.kl:system/usr/keylayout/sci-keypad.kl \
	$(LOCAL_PATH)/keylayout/sec_touchscreen.kl:system/usr/keylayout/sec_touchscreen.kl

# Audio
PRODUCT_COPY_FILES += \
	$(LOCAL_PATH)/audio/codec_pga.xml:system/etc/codec_pga.xml

PRODUCT_PACKAGES += \
	audio.a2dp.default \
	audio.usb.default \
	audio.r_submix.default

# Camera & Charger
PRODUCT_PACKAGES += \
	Snap \
	charger_res_images

# Filesystem tools
PRODUCT_PACKAGES += \
	fsck.f2fs \
	f2fstat \
	fibmap.f2fs \
	mkfs.f2fs \
	setup_fs

# Media codecs (stock media_codecs.xml & media_profiles.xml provided by vendor repo)
PRODUCT_COPY_FILES += \
	frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:system/etc/media_codecs_google_audio.xml \
	frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:system/etc/media_codecs_google_telephony.xml \
	frameworks/av/media/libstagefright/data/media_codecs_google_video_le.xml:system/etc/media_codecs_google_video_le.xml \
	frameworks/av/media/libstagefright/data/media_codecs_google_video.xml:system/etc/media_codecs_google_video.xml

# Hardware permissions (verified from SM-J106H /system/etc/permissions)
PRODUCT_COPY_FILES += \
	frameworks/native/data/etc/handheld_core_hardware.xml:system/etc/permissions/handheld_core_hardware.xml \
	frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:system/etc/permissions/android.hardware.camera.flash-autofocus.xml \
	frameworks/native/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml \
	frameworks/native/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml \
	frameworks/native/data/etc/android.hardware.wifi.direct.xml:system/etc/permissions/android.hardware.wifi.direct.xml \
	frameworks/native/data/etc/android.hardware.sensor.accelerometer.xml:system/etc/permissions/android.hardware.sensor.accelerometer.xml \
	frameworks/native/data/etc/android.hardware.faketouch.xml:system/etc/permissions/android.hardware.faketouch.xml \
	frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
	frameworks/native/data/etc/android.hardware.touchscreen.multitouch.distinct.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.distinct.xml \
	frameworks/native/data/etc/android.hardware.touchscreen.multitouch.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.xml \
	frameworks/native/data/etc/android.hardware.touchscreen.xml:system/etc/permissions/android.hardware.touchscreen.xml \
	frameworks/native/data/etc/android.hardware.usb.accessory.xml:system/etc/permissions/android.hardware.usb.accessory.xml \
	frameworks/native/data/etc/android.hardware.usb.host.xml:system/etc/permissions/android.hardware.usb.host.xml \
	frameworks/native/data/etc/android.software.sip.voip.xml:system/etc/permissions/android.software.sip.voip.xml \
	frameworks/native/data/etc/android.hardware.telephony.gsm.xml:system/etc/permissions/android.hardware.telephony.gsm.xml \
	frameworks/native/data/etc/android.hardware.location.gps.xml:system/etc/permissions/android.hardware.location.gps.xml \
	frameworks/native/data/etc/android.hardware.bluetooth.xml:system/etc/permissions/android.hardware.bluetooth.xml \
	frameworks/native/data/etc/android.hardware.bluetooth_le.xml:system/etc/permissions/android.hardware.bluetooth_le.xml \
	frameworks/native/data/etc/android.software.midi.xml:system/etc/permissions/android.software.midi.xml

# Graphics, Lights, Power, OMX, Audio/Camera/WCN/GPS Shims & Telephony
PRODUCT_PACKAGES += \
	libion \
	lights.sc8830 \
	power.sc8830 \
	gps.sc8830 \
	libstagefrighthw \
	libsecaudioinfo \
	libface_finder \
	libengfm \
	libgps_shim \
	libxml2 \
	Stk \
	libril_shim \
	libreference-ril_sp_wrap \
	libstlport

# Wi-Fi & USB
PRODUCT_COPY_FILES += \
	$(LOCAL_PATH)/wifi/wpa_supplicant.conf:system/etc/wifi/wpa_supplicant.conf \
	$(LOCAL_PATH)/wifi/wpa_supplicant_overlay.conf:system/etc/wifi/wpa_supplicant_overlay.conf \
	$(LOCAL_PATH)/wifi/p2p_supplicant_overlay.conf:system/etc/wifi/p2p_supplicant_overlay.conf

PRODUCT_PACKAGES += \
	dhcpcd.conf \
	hostapd \
	wpa_supplicant \
	com.android.future.usb.accessory

ADDITIONAL_DEFAULT_PROPERTIES += \
	ro.secure=0 \
	ro.adb.secure=0 \
	ro.debuggable=1 \
	persist.sys.root_access=3 \
	persist.service.adb.enable=1 \
	persist.sys.usb.config=mtp,adb
