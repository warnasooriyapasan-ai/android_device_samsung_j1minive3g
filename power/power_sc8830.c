/*
 * Copyright (C) 2012 The Android Open Source Project
 * Copyright (C) 2014-2026 The LineageOS Project
 *
 * Open-source Power HAL for Samsung Galaxy J1 Mini Prime (SM-J106H / sc8830).
 * Supports interactive governor boostpulse, io_is_busy on screen on/off,
 * and LineageOS power profiles (Power Save / Balanced / Performance).
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LOG_TAG "SC8830PowerHAL"
#include <log/log.h>

#include <hardware/hardware.h>
#include <hardware/power.h>

#define PARAM_MAXLEN          16

#define CPU_SYSFS_PATH        "/sys/devices/system/cpu"
#define CPUFREQ_SYSFS_PATH    CPU_SYSFS_PATH "/cpufreq"
#define SCALING_GOVERNOR_PATH CPU_SYSFS_PATH "/cpu0/cpufreq/scaling_governor"
#define SCALING_MAX_FREQ_PATH CPU_SYSFS_PATH "/cpu0/cpufreq/scaling_max_freq"
#define SCALING_MIN_FREQ_PATH CPU_SYSFS_PATH "/cpu0/cpufreq/scaling_min_freq"
#define CPUINFO_MAX_FREQ_PATH CPU_SYSFS_PATH "/cpu0/cpufreq/cpuinfo_max_freq"
#define CPUINFO_MIN_FREQ_PATH CPU_SYSFS_PATH "/cpu0/cpufreq/cpuinfo_min_freq"

#define HISPEED_FREQ_NODE     "hispeed_freq"
#define IO_IS_BUSY_NODE       "io_is_busy"
#define BOOSTPULSE_NODE       "boostpulse"

enum power_profile_e {
    PROFILE_POWER_SAVE = 0,
    PROFILE_BALANCED,
    PROFILE_HIGH_PERFORMANCE
};

struct sc8830_power_module {
    struct power_module base;
    pthread_mutex_t lock;
    int boostpulse_fd;
    int boostpulse_warned;
    char governor[32];
    char interactive_dir[96];
    char cpu_min_freq[PARAM_MAXLEN];
    char cpu_hispeed_freq[PARAM_MAXLEN];
    char cpu_max_freq[PARAM_MAXLEN];
    enum power_profile_e current_profile;
    bool initialized;
};

static int sysfs_read(const char *path, char *buf, size_t len) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }

    ssize_t n = read(fd, buf, len - 1);
    close(fd);
    if (n < 0) {
        return -1;
    }

    buf[n] = '\0';
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ')) {
        buf[--n] = '\0';
    }
    return 0;
}

static int sysfs_write(const char *path, const char *s) {
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        return -1;
    }

    ssize_t n = write(fd, s, strlen(s));
    close(fd);
    return (n < 0) ? -1 : 0;
}

static void interactive_write(struct sc8830_power_module *pwr, const char *node, const char *val) {
    if (pwr->interactive_dir[0] == '\0') {
        return;
    }
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", pwr->interactive_dir, node);
    sysfs_write(path, val);
}

static int interactive_read(struct sc8830_power_module *pwr, const char *node, char *buf, size_t len) {
    if (pwr->interactive_dir[0] == '\0') {
        return -1;
    }
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", pwr->interactive_dir, node);
    return sysfs_read(path, buf, len);
}

static void boostpulse_open(struct sc8830_power_module *pwr) {
    if (pwr->boostpulse_fd >= 0 || pwr->interactive_dir[0] == '\0') {
        return;
    }
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", pwr->interactive_dir, BOOSTPULSE_NODE);
    pwr->boostpulse_fd = open(path, O_WRONLY);
    if (pwr->boostpulse_fd < 0 && !pwr->boostpulse_warned) {
        ALOGW("Could not open %s: %s", path, strerror(errno));
        pwr->boostpulse_warned = 1;
    }
}

static void send_boostpulse(struct sc8830_power_module *pwr) {
    boostpulse_open(pwr);
    if (pwr->boostpulse_fd < 0) {
        return;
    }
    if (write(pwr->boostpulse_fd, "1", 1) < 0) {
        close(pwr->boostpulse_fd);
        pwr->boostpulse_fd = -1;
    }
}

static void set_power_profile(struct sc8830_power_module *pwr, enum power_profile_e profile) {
    if (!pwr->initialized || pwr->current_profile == profile) {
        return;
    }

    switch (profile) {
    case PROFILE_POWER_SAVE:
        if (pwr->cpu_min_freq[0] != '\0') {
            sysfs_write(SCALING_MAX_FREQ_PATH, pwr->cpu_min_freq);
        }
        ALOGI("Power profile set to POWER_SAVE (max=%s)", pwr->cpu_min_freq);
        break;
    case PROFILE_BALANCED:
        if (pwr->cpu_hispeed_freq[0] != '\0') {
            sysfs_write(SCALING_MAX_FREQ_PATH, pwr->cpu_hispeed_freq);
        } else if (pwr->cpu_max_freq[0] != '\0') {
            sysfs_write(SCALING_MAX_FREQ_PATH, pwr->cpu_max_freq);
        }
        ALOGI("Power profile set to BALANCED (max=%s)", pwr->cpu_hispeed_freq);
        break;
    case PROFILE_HIGH_PERFORMANCE:
        if (pwr->cpu_max_freq[0] != '\0') {
            sysfs_write(SCALING_MAX_FREQ_PATH, pwr->cpu_max_freq);
        }
        ALOGI("Power profile set to HIGH_PERFORMANCE (max=%s)", pwr->cpu_max_freq);
        break;
    default:
        return;
    }

    pwr->current_profile = profile;
}

static void sc8830_power_init(struct power_module *module) {
    struct sc8830_power_module *pwr = (struct sc8830_power_module *)module;

    pthread_mutex_lock(&pwr->lock);

    if (sysfs_read(SCALING_GOVERNOR_PATH, pwr->governor, sizeof(pwr->governor)) == 0) {
        if (strncmp(pwr->governor, "interactive", 11) == 0) {
            snprintf(pwr->interactive_dir, sizeof(pwr->interactive_dir),
                     "%s/%s", CPUFREQ_SYSFS_PATH, pwr->governor);
        }
    }

    if (sysfs_read(CPUINFO_MIN_FREQ_PATH, pwr->cpu_min_freq, sizeof(pwr->cpu_min_freq)) < 0) {
        sysfs_read(SCALING_MIN_FREQ_PATH, pwr->cpu_min_freq, sizeof(pwr->cpu_min_freq));
    }
    if (sysfs_read(CPUINFO_MAX_FREQ_PATH, pwr->cpu_max_freq, sizeof(pwr->cpu_max_freq)) < 0) {
        sysfs_read(SCALING_MAX_FREQ_PATH, pwr->cpu_max_freq, sizeof(pwr->cpu_max_freq));
    }
    if (interactive_read(pwr, HISPEED_FREQ_NODE, pwr->cpu_hispeed_freq,
                         sizeof(pwr->cpu_hispeed_freq)) < 0) {
        strlcpy(pwr->cpu_hispeed_freq, pwr->cpu_max_freq, sizeof(pwr->cpu_hispeed_freq));
    }

    boostpulse_open(pwr);
    pwr->current_profile = PROFILE_BALANCED;
    pwr->initialized = true;

    ALOGI("Initialized SC8830 Power HAL (gov=%s, min=%s, hispeed=%s, max=%s)",
          pwr->governor, pwr->cpu_min_freq, pwr->cpu_hispeed_freq, pwr->cpu_max_freq);

    pthread_mutex_unlock(&pwr->lock);
}

static void sc8830_power_set_interactive(struct power_module *module, int on) {
    struct sc8830_power_module *pwr = (struct sc8830_power_module *)module;

    pthread_mutex_lock(&pwr->lock);
    interactive_write(pwr, IO_IS_BUSY_NODE, on ? "1" : "0");
    pthread_mutex_unlock(&pwr->lock);
}

static void sc8830_power_hint(struct power_module *module, power_hint_t hint, void *data) {
    struct sc8830_power_module *pwr = (struct sc8830_power_module *)module;

    pthread_mutex_lock(&pwr->lock);

    switch (hint) {
    case POWER_HINT_INTERACTION:
    case POWER_HINT_LAUNCH:
        if (pwr->current_profile != PROFILE_POWER_SAVE) {
            send_boostpulse(pwr);
        }
        break;
    case POWER_HINT_LOW_POWER:
        if (data != NULL && *(int *)data != 0) {
            set_power_profile(pwr, PROFILE_POWER_SAVE);
        } else {
            set_power_profile(pwr, PROFILE_BALANCED);
        }
        break;
    case POWER_HINT_SET_PROFILE:
        if (data != NULL) {
            set_power_profile(pwr, (enum power_profile_e)(*(int32_t *)data));
        }
        break;
    default:
        break;
    }

    pthread_mutex_unlock(&pwr->lock);
}

static int sc8830_get_feature(struct power_module *module __unused, feature_t feature) {
    if (feature == POWER_FEATURE_SUPPORTED_PROFILES) {
        return 3;
    }
    return -1;
}

static struct hw_module_methods_t power_module_methods = {
    .open = NULL,
};

struct sc8830_power_module HAL_MODULE_INFO_SYM = {
    .base = {
        .common = {
            .tag = HARDWARE_MODULE_TAG,
            .module_api_version = POWER_MODULE_API_VERSION_0_3,
            .hal_api_version = HARDWARE_HAL_API_VERSION,
            .id = POWER_HARDWARE_MODULE_ID,
            .name = "SC8830 Power HAL",
            .author = "The LineageOS Project",
            .methods = &power_module_methods,
        },
        .init = sc8830_power_init,
        .setInteractive = sc8830_power_set_interactive,
        .powerHint = sc8830_power_hint,
        .getFeature = sc8830_get_feature,
    },
    .lock = PTHREAD_MUTEX_INITIALIZER,
    .boostpulse_fd = -1,
    .boostpulse_warned = 0,
    .current_profile = PROFILE_BALANCED,
    .initialized = false,
};
