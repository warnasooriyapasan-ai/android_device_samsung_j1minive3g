LOCAL_PATH := $(call my-dir)

define add-rootdir-file
include $$(CLEAR_VARS)
LOCAL_MODULE       := $(1)
LOCAL_MODULE_TAGS  := optional eng
LOCAL_MODULE_CLASS := ETC
LOCAL_SRC_FILES    := etc/$(1)
LOCAL_MODULE_PATH  := $$(TARGET_ROOT_OUT)
include $$(BUILD_PREBUILT)
endef

$(eval $(call add-rootdir-file,fstab.sc8830))
$(eval $(call add-rootdir-file,init.board.rc))
$(eval $(call add-rootdir-file,init.gps.rc))
$(eval $(call add-rootdir-file,init.j1minive3g.rc))
$(eval $(call add-rootdir-file,init.j1minive3g_base.rc))
$(eval $(call add-rootdir-file,init.rilcommon.rc))
$(eval $(call add-rootdir-file,init.sc8830.rc))
$(eval $(call add-rootdir-file,init.sc8830.usb.rc))
$(eval $(call add-rootdir-file,init.sc8830_ss.rc))
$(eval $(call add-rootdir-file,init.wifi.rc))
$(eval $(call add-rootdir-file,ueventd.sc8830.rc))
