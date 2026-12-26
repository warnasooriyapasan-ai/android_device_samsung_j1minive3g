/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * GPS HAL compatibility wrapper for Samsung Galaxy J1 Mini Prime (SM-J106H).
 *
 * Stock Android 6.0.1 Samsung LSI Harrier GNSS HAL (/system/lib/hw/gps.default.so)
 * strictly checks callbacks->size == 40 (0x28, Marshmallow GpsCallbacks),
 * rejecting Android 7.1.2's 48-byte (0x30) GpsCallbacks struct.
 * This wrapper loads gps.default.so and adapts GpsCallbacks to 40 bytes while
 * forwarding all other GpsInterface calls directly.
 */

#define LOG_TAG "gps_sc8830_wrapper"

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __ANDROID__
#include <dlfcn.h>
#include <log/log.h>
#include <hardware/gps.h>
#include <hardware/hardware.h>
#else
/* Standalone local cross-compile fallback definitions (ABI-identical to AOSP arm32) */
#define RTLD_NOW 0x0000
extern void *dlopen(const char *filename, int flag);
extern void *dlsym(void *handle, const char *symbol);
extern char *dlerror(void);
#define ALOGI(...) ((void)0)
#define ALOGE(...) ((void)0)
#define HARDWARE_MODULE_TAG 0x48574d54
#define HARDWARE_DEVICE_TAG 0x48574454
#define HARDWARE_HAL_API_VERSION 0x0100
#define HARDWARE_MODULE_API_VERSION(maj,min) (((maj) << 8) | (min))
#define GPS_HARDWARE_MODULE_ID "gps"
#define HAL_MODULE_INFO_SYM HMI

struct hw_module_t;
struct hw_device_t;
struct hw_module_methods_t {
    int (*open)(const struct hw_module_t *module, const char *id, struct hw_device_t **device);
};
struct hw_module_t {
    uint32_t tag;
    uint16_t module_api_version;
    uint16_t hal_api_version;
    const char *id;
    const char *name;
    const char *author;
    struct hw_module_methods_t *methods;
    void *dso;
    uint32_t reserved[8];
};
struct hw_device_t {
    uint32_t tag;
    uint32_t version;
    struct hw_module_t *module;
    uint32_t reserved[12];
    int (*close)(struct hw_device_t *device);
};
typedef struct {
    size_t size;
    void *location_cb;
    void *status_cb;
    void *sv_status_cb;
    void *nmea_cb;
    void *set_capabilities_cb;
    void *acquire_wakelock_cb;
    void *release_wakelock_cb;
    void *create_thread_cb;
    void *request_utc_time_cb;
    void *set_system_info_cb;
    void *gnss_sv_status_cb;
} GpsCallbacks;
typedef int64_t GpsUtcTime;
typedef uint16_t GpsAidingData;
typedef uint32_t GpsPositionMode;
typedef uint32_t GpsPositionRecurrence;
typedef struct {
    size_t size;
    int (*init)(GpsCallbacks *callbacks);
    int (*start)(void);
    int (*stop)(void);
    void (*cleanup)(void);
    int (*inject_time)(GpsUtcTime time, int64_t timeReference, int uncertainty);
    int (*inject_location)(double latitude, double longitude, float accuracy);
    void (*delete_aiding_data)(GpsAidingData flags);
    int (*set_position_mode)(GpsPositionMode mode, GpsPositionRecurrence recurrence,
                             uint32_t min_interval, uint32_t preferred_accuracy,
                             uint32_t preferred_time);
    const void *(*get_extension)(const char *name);
} GpsInterface;
struct gps_device_t {
    struct hw_device_t common;
    const GpsInterface *(*get_gps_interface)(struct gps_device_t *dev);
};
#endif

/* Exact 40-byte (0x28) Marshmallow GpsCallbacks layout expected by stock gps.default.so */
typedef struct {
    size_t size;
    void *location_cb;
    void *status_cb;
    void *sv_status_cb;
    void *nmea_cb;
    void *set_capabilities_cb;
    void *acquire_wakelock_cb;
    void *release_wakelock_cb;
    void *create_thread_cb;
    void *request_utc_time_cb;
} GpsCallbacks_M;

static void *g_vendor_dl = NULL;
static struct gps_device_t *g_vendor_dev = NULL;
static const GpsInterface *g_vendor_iface = NULL;
static GpsCallbacks_M g_m_callbacks;

static int wrapper_gps_init(GpsCallbacks *callbacks) {
    if (g_vendor_iface == NULL || g_vendor_iface->init == NULL || callbacks == NULL) {
        return -1;
    }

    memset(&g_m_callbacks, 0, sizeof(g_m_callbacks));
    size_t copy_len = callbacks->size < sizeof(g_m_callbacks) ? callbacks->size : sizeof(g_m_callbacks);
    memcpy(&g_m_callbacks, callbacks, copy_len);
    g_m_callbacks.size = sizeof(GpsCallbacks_M); /* 40 bytes (0x28) */

    ALOGI("Adapting GpsCallbacks size %zu -> %zu for stock Harrier GNSS HAL",
          callbacks->size, g_m_callbacks.size);

    return g_vendor_iface->init((GpsCallbacks *)&g_m_callbacks);
}

static int wrapper_gps_start(void) {
    return (g_vendor_iface && g_vendor_iface->start) ? g_vendor_iface->start() : -1;
}

static int wrapper_gps_stop(void) {
    return (g_vendor_iface && g_vendor_iface->stop) ? g_vendor_iface->stop() : -1;
}

static void wrapper_gps_cleanup(void) {
    if (g_vendor_iface && g_vendor_iface->cleanup) {
        g_vendor_iface->cleanup();
    }
}

static int wrapper_gps_inject_time(GpsUtcTime time, int64_t timeReference, int uncertainty) {
    return (g_vendor_iface && g_vendor_iface->inject_time)
            ? g_vendor_iface->inject_time(time, timeReference, uncertainty) : 0;
}

static int wrapper_gps_inject_location(double latitude, double longitude, float accuracy) {
    return (g_vendor_iface && g_vendor_iface->inject_location)
            ? g_vendor_iface->inject_location(latitude, longitude, accuracy) : 0;
}

static void wrapper_gps_delete_aiding_data(GpsAidingData flags) {
    if (g_vendor_iface && g_vendor_iface->delete_aiding_data) {
        g_vendor_iface->delete_aiding_data(flags);
    }
}

static int wrapper_gps_set_position_mode(GpsPositionMode mode, GpsPositionRecurrence recurrence,
                                         uint32_t min_interval, uint32_t preferred_accuracy,
                                         uint32_t preferred_time) {
    return (g_vendor_iface && g_vendor_iface->set_position_mode)
            ? g_vendor_iface->set_position_mode(mode, recurrence, min_interval,
                                                preferred_accuracy, preferred_time) : -1;
}

static const void *wrapper_gps_get_extension(const char *name) {
    return (g_vendor_iface && g_vendor_iface->get_extension)
            ? g_vendor_iface->get_extension(name) : NULL;
}

static const GpsInterface g_wrapper_gps_interface = {
    .size = sizeof(GpsInterface),
    .init = wrapper_gps_init,
    .start = wrapper_gps_start,
    .stop = wrapper_gps_stop,
    .cleanup = wrapper_gps_cleanup,
    .inject_time = wrapper_gps_inject_time,
    .inject_location = wrapper_gps_inject_location,
    .delete_aiding_data = wrapper_gps_delete_aiding_data,
    .set_position_mode = wrapper_gps_set_position_mode,
    .get_extension = wrapper_gps_get_extension,
};

static const GpsInterface *wrapper_get_gps_interface(struct gps_device_t *dev) {
    (void)dev;
    if (g_vendor_dev == NULL || g_vendor_dev->get_gps_interface == NULL) {
        return NULL;
    }
    if (g_vendor_iface == NULL) {
        g_vendor_iface = g_vendor_dev->get_gps_interface(g_vendor_dev);
    }
    return g_vendor_iface ? &g_wrapper_gps_interface : NULL;
}

static int wrapper_gps_close(struct hw_device_t *device) {
    if (g_vendor_dev && g_vendor_dev->common.close) {
        g_vendor_dev->common.close(&g_vendor_dev->common);
    }
    g_vendor_dev = NULL;
    g_vendor_iface = NULL;
    if (device) {
        free(device);
    }
    return 0;
}

static int wrapper_open_gps(const struct hw_module_t *module, char const *name,
                            struct hw_device_t **device) {
    if (g_vendor_dl == NULL) {
        g_vendor_dl = dlopen("/system/lib/hw/gps.default.so", RTLD_NOW);
        if (g_vendor_dl == NULL) {
            ALOGE("Failed to dlopen /system/lib/hw/gps.default.so: %s", dlerror());
            return -EINVAL;
        }
    }

    struct hw_module_t *vendor_mod = (struct hw_module_t *)dlsym(g_vendor_dl, "HMI");
    if (vendor_mod == NULL || vendor_mod->methods == NULL || vendor_mod->methods->open == NULL) {
        ALOGE("Invalid HMI symbol in /system/lib/hw/gps.default.so");
        return -EINVAL;
    }

    struct hw_device_t *vdev = NULL;
    int rc = vendor_mod->methods->open(vendor_mod, name, &vdev);
    if (rc != 0 || vdev == NULL) {
        ALOGE("Vendor GPS open failed: %d", rc);
        return rc != 0 ? rc : -EINVAL;
    }
    g_vendor_dev = (struct gps_device_t *)vdev;

    struct gps_device_t *dev = (struct gps_device_t *)calloc(1, sizeof(struct gps_device_t));
    if (dev == NULL) {
        return -ENOMEM;
    }

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = 0;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = wrapper_gps_close;
    dev->get_gps_interface = wrapper_get_gps_interface;

    *device = &dev->common;
    ALOGI("Opened stock Harrier GNSS HAL via gps.sc8830 wrapper");
    return 0;
}

static struct hw_module_methods_t gps_module_methods = {
    .open = wrapper_open_gps,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .module_api_version = HARDWARE_MODULE_API_VERSION(1, 0),
    .hal_api_version = HARDWARE_HAL_API_VERSION,
    .id = GPS_HARDWARE_MODULE_ID,
    .name = "SM-J106H Harrier GPS HAL Wrapper",
    .author = "The LineageOS Project",
    .methods = &gps_module_methods,
};
