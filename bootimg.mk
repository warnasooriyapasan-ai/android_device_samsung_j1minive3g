LOCAL_PATH := $(call my-dir)

FLASH_IMAGE_TARGET ?= $(PRODUCT_OUT)/recovery.tar
INSTALLED_BOOTIMAGE_TARGET := $(PRODUCT_OUT)/boot.img

# Generate Spreadtrum master device tree image (dt.img)
ifeq ($(strip $(TARGET_PREBUILT_DTB)),)
DTBTOOL_NAME := $(TARGET_CUSTOM_DTBTOOL)
DTBTOOL := $(HOST_OUT_EXECUTABLES)/$(DTBTOOL_NAME)$(HOST_EXECUTABLE_SUFFIX)
INSTALLED_DTIMAGE_TARGET := $(PRODUCT_OUT)/dt.img

possible_dtb_dirs = $(KERNEL_OUT)/arch/arm/boot/dts/
dtb_dir = $(KERNEL_OUT)/arch/arm/boot/dts/

define build-dtimage-target
	$(call pretty,"Target dt image: $@")
	$(hide) $(DTBTOOL) $(BOARD_DTBTOOL_ARGS) -o $@ -s $(BOARD_KERNEL_PAGESIZE) -p $(KERNEL_OUT)/scripts/dtc/ $(dtb_dir)
	$(hide) chmod a+r $@
endef

$(INSTALLED_DTIMAGE_TARGET): $(DTBTOOL) $(INSTALLED_KERNEL_TARGET)
	$(build-dtimage-target)
	@echo -e ${CL_CYN}"Made DT image: $@"${CL_RST}
else
INSTALLED_DTIMAGE_TARGET := $(TARGET_PREBUILT_DTB)
endif

SEPOL_V29_TOOL := $(HOST_OUT_EXECUTABLES)/sepol_v29

$(SEPOL_V29_TOOL): $(LOCAL_PATH)/tools/sepol_v29.c
	@mkdir -p $(dir $@)
	$(hide) gcc -O2 $< /usr/lib/x86_64-linux-gnu/libsepol.a -o $@

$(INSTALLED_BOOTIMAGE_TARGET): $(MKBOOTIMG) $(MKBOOTFS) $(MINIGZIP) $(SEPOL_V29_TOOL) $(INSTALLED_DTIMAGE_TARGET) $(INTERNAL_BOOTIMAGE_FILES) $(BOOTIMAGE_EXTRA_DEPS)
	@echo -e ${CL_GRN}"----- Converting sepolicy to v29 for Linux 3.10.65 and repacking ramdisk ------"${CL_RST}
	$(hide) $(SEPOL_V29_TOOL) $(TARGET_ROOT_OUT)/sepolicy $(TARGET_ROOT_OUT)/sepolicy.v29 --permissive
	$(hide) mv $(TARGET_ROOT_OUT)/sepolicy.v29 $(TARGET_ROOT_OUT)/sepolicy
	$(hide) $(MKBOOTFS) -d $(TARGET_OUT) $(TARGET_ROOT_OUT) | $(BOOT_RAMDISK_COMPRESSOR) > $(INSTALLED_RAMDISK_TARGET)
	@echo -e ${CL_GRN}"----- Making boot image ------"${CL_RST}
	$(hide) $(MKBOOTIMG) $(INTERNAL_BOOTIMAGE_ARGS) $(BOARD_MKBOOTIMG_ARGS) --output $@
	@echo -e ${CL_CYN}"Made boot image: $@"${CL_RST}
	@echo -e ${CL_GRN}"----- Appending SEANDROIDENFORCE for Samsung bootloader ------"${CL_RST}
	$(hide) echo -n "SEANDROIDENFORCE" >> $(INSTALLED_BOOTIMAGE_TARGET)
	$(hide) $(call assert-max-image-size,$@,$(BOARD_BOOTIMAGE_PARTITION_SIZE),raw)

$(INSTALLED_RECOVERYIMAGE_TARGET): $(MKBOOTIMG) $(INSTALLED_DTIMAGE_TARGET) $(recovery_kernel) $(recovery_ramdisk)
	@echo -e ${CL_GRN}"----- Making recovery image ------"${CL_RST}
	$(hide) $(MKBOOTIMG) $(INTERNAL_RECOVERYIMAGE_ARGS) $(BOARD_MKBOOTIMG_ARGS) --output $@ --id > $(RECOVERYIMAGE_ID_FILE)
	@echo -e ${CL_CYN}"Made recovery image: $@"${CL_RST}
	@echo -e ${CL_GRN}"----- Appending SEANDROIDENFORCE for Samsung bootloader ------"${CL_RST}
	$(hide) echo -n "SEANDROIDENFORCE" >> $(INSTALLED_RECOVERYIMAGE_TARGET)
	$(hide) $(call assert-max-image-size,$@,$(BOARD_RECOVERYIMAGE_PARTITION_SIZE),raw)
	$(hide) tar -C $(PRODUCT_OUT) -H ustar -c recovery.img > $(FLASH_IMAGE_TARGET)
	@echo -e ${CL_CYN}"Made Odin flashable recovery tar: ${FLASH_IMAGE_TARGET}"${CL_RST}
