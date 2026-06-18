# APPEXPlayer - Device Makefile
# AOSP device configuration for virtual Android device

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base.mk)

PRODUCT_NAME := appex_android
PRODUCT_DEVICE := appex
PRODUCT_BRAND := APPEX
PRODUCT_MODEL := APPEXPlayer-1
PRODUCT_MANUFACTURER := APPEX

# Kernel
TARGET_NO_KERNEL := false
TARGET_KERNEL_ARCH := x86_64
TARGET_KERNEL_CROSS_COMPILE_PREFIX := x86_64-linux-android-
BOARD_KERNEL_CMDLINE := \
    console=ttyS0 \
    androidboot.console=ttyS0 \
    androidboot.hardware=appex \
    androidboot.selinux=permissive \
    root=/dev/vda \
    virtio_mmio.device=4K@0xFEB00000:2 \
    virtio_mmio.device=4K@0xFEB00200:1 \
    virtio_mmio.device=4K@0xFEB00400:3 \
    quiet

# Partitions
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1073741824  # 1GB
BOARD_USERDATAIMAGE_PARTITION_SIZE := 2147483648  # 2GB
BOARD_VENDORIMAGE_PARTITION_SIZE := 268435456     # 256MB
BOARD_FLASH_BLOCK_SIZE := 4096
BOARD_VENDORIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_USERDATAIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_SYSTEMIMAGE_FILE_SYSTEM_TYPE := ext4

# Graphics
USE_OPENGL_RENDERER := true
TARGET_USES_HWC2 := false
TARGET_RUNNING_WITHOUT_SYNC_FRAMEWORK := true
NUM_FRAMEBUFFER_SURFACE_BUFFERS := 3

# Boot
BOARD_BOOTIMAGE_PARTITION_SIZE := 67108864
BOARD_BUILD_SYSTEM_ROOT_IMAGE := true

# SELinux
BOARD_SEPOLICY_VERS := 30
SELINUX_IGNORE_NEVERALLOWS := true
BOARD_SEPOLICY_DIRS += device/appex/sepolicy

# Enable virtio drivers
BOARD_KERNEL_MODULES += \
    virtio.ko \
    virtio_ring.ko \
    virtio_mmio.ko \
    virtio_blk.ko \
    virtio_net.ko \
    virtio_console.ko

# HALs
PRODUCT_PACKAGES += \
    audio.primary.default \
    gralloc.default \
    hwcomposer.default \
    lights.default \
    power.appex \
    sensors.default

# Remove unnecessary packages
PRODUCT_PACKAGES += \

# Remove Google apps (not needed for gaming)
PRODUCT_PACKAGES -= \
    Calendar \
    CalendarProvider \
    Email \
    Exchange \
    PrintSpooler \
    EasterEgg

# Minimum packages for gaming
PRODUCT_PACKAGES += \
    Launcher3 \
    Settings \
    SystemUI \
    SurfaceFlinger \
    services \
    wm

# Copy proprietary files
PRODUCT_COPY_FILES += \
    device/appex/build.prop:system/build.prop \
    device/appex/init.rc:root/init.rc \
    device/appex/fstab:root/fstab.appex

# Dalvik/ART configuration
PRODUCT_PROPERTY_OVERRIDES += \
    dalvik.vm.heapstartsize=8m \
    dalvik.vm.heapgrowthlimit=256m \
    dalvik.vm.heapsize=512m \
    dalvik.vm.heaptargetutilization=0.75 \
    dalvik.vm.heapminfree=512k \
    dalvik.vm.heapmaxfree=8m
