/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * Open-source Lights HAL for Samsung Galaxy J1 Mini Prime (SM-J106H / j1minive3g)
 * Controls /sys/class/backlight/panel/brightness (ktd2801-bl, 0..255)
 */

#define LOG_TAG "lights.sc8830"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <cutils/log.h>
#include <hardware/hardware.h>
#include <hardware/lights.h>

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *const LCD_FILE = "/sys/class/backlight/panel/brightness";

static int write_int(const char *path, int value) {
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        ALOGE("write_int failed to open %s: %s", path, strerror(errno));
        return -errno;
    }
    char buffer[20];
    int bytes = snprintf(buffer, sizeof(buffer), "%d\n", value);
    ssize_t amt = write(fd, buffer, (size_t)bytes);
    int err = (amt < 0) ? -errno : 0;
    close(fd);
    return err;
}

static int rgb_to_brightness(struct light_state_t const *state) {
    int color = state->color & 0x00ffffff;
    return ((77 * ((color >> 16) & 0x00ff))
            + (150 * ((color >> 8) & 0x00ff))
            + (29 * (color & 0x00ff))) >> 8;
}

static int set_light_backlight(struct light_device_t *dev,
                               struct light_state_t const *state) {
    (void)dev;
    int brightness = rgb_to_brightness(state);
    pthread_mutex_lock(&g_lock);
    int err = write_int(LCD_FILE, brightness);
    pthread_mutex_unlock(&g_lock);
    return err;
}

static int set_light_noop(struct light_device_t *dev,
                          struct light_state_t const *state) {
    (void)dev;
    (void)state;
    return 0;
}

static int close_lights(struct light_device_t *dev) {
    free(dev);
    return 0;
}

static int open_lights(const struct hw_module_t *module, char const *name,
                       struct hw_device_t **device) {
    int (*set_light)(struct light_device_t *dev,
                     struct light_state_t const *state);

    if (strcmp(LIGHT_ID_BACKLIGHT, name) == 0) {
        set_light = set_light_backlight;
    } else if (strcmp(LIGHT_ID_BUTTONS, name) == 0 ||
               strcmp(LIGHT_ID_KEYBOARD, name) == 0 ||
               strcmp(LIGHT_ID_BATTERY, name) == 0 ||
               strcmp(LIGHT_ID_NOTIFICATIONS, name) == 0 ||
               strcmp(LIGHT_ID_ATTENTION, name) == 0) {
        set_light = set_light_noop;
    } else {
        return -EINVAL;
    }

    struct light_device_t *dev = calloc(1, sizeof(struct light_device_t));
    if (!dev) return -ENOMEM;

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = 0;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = (int (*)(struct hw_device_t *))close_lights;
    dev->set_light = set_light;

    *device = (struct hw_device_t *)dev;
    return 0;
}

static struct hw_module_methods_t lights_module_methods = {
    .open = open_lights,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .version_major = 1,
    .version_minor = 0,
    .id = LIGHTS_HARDWARE_MODULE_ID,
    .name = "SM-J106H (j1minive3g) Lights Module",
    .author = "The LineageOS Project",
    .methods = &lights_module_methods,
};
