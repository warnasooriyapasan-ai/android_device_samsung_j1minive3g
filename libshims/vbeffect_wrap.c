/*
 * Spreadtrum SC7727SE / SC8830 (SM-J106H / j1minive3g) Audio HAL Compatibility Wrapper.
 *
 * Wraps /system/lib/libvbeffect_orig.so to fix two critical issues when running
 * stock SM-J106H (Android 6.0.1) audio.primary.sc8830.so alongside SC8830
 * libnvexchange.so / libvbeffect.so and AOSP libtinyalsa.so on LineageOS 14.1:
 *
 *  1. AUDIO_TOTAL_T stride mismatch (3344 vs 3360 bytes per mode):
 *     libnvexchange.so & libvbeffect.so use 3344 (0xd10) bytes/mode with a
 *     16-byte mode_name at +0x220, while SM-J106H audio.primary.sc8830.so
 *     allocates and reads 3360 (0xd20) bytes/mode with a 32-byte mode_name
 *     (all audio_arm fields from +0x230 onward are shifted by +16 bytes).
 *     Because of this mismatch, GetAudio_outpga_nv / GetAudio_inpga_nv /
 *     SetAudio_PaConfig_by_devices all read 0x0 (zero speaker PA config, zero
 *     DAC PGA gain, zero mic boost/ADC capture gain).
 *     After libvbeffect_orig.so finishes create_vb_effect_params() (generating
 *     /data/local/media/vbc_eq from the 4x3344 layout), we expand the buffer
 *     in-place to 4x3360 so audio.primary.sc8830.so reads every exact stock
 *     PA, speaker, earpiece, headset, and voice-call mic gain.
 *
 *  2. Real pcm_set_samplerate() via libtinyalsa.so's pcm_ioctl():
 *     Implements Spreadtrum's in-call sample-rate switching (8kHz <-> 16kHz WB)
 *     using SNDRV_PCM_IOCTL_HW_PARAMS instead of a no-op stub.
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sound/asound.h>

#ifdef __ANDROID__
#include <android/log.h>
#define ALOGI(...) __android_log_print(ANDROID_LOG_INFO, "VBEFFECT_WRAP", __VA_ARGS__)
#define ALOGE(...) __android_log_print(ANDROID_LOG_ERROR, "VBEFFECT_WRAP", __VA_ARGS__)
#else
#define ALOGI(...) ((void)0)
#define ALOGE(...) ((void)0)
#endif

#define NV_STRIDE_OLD 3344 /* 0xd10 (libnvexchange / libvbeffect) */
#define NV_STRIDE_NEW 3360 /* 0xd20 (SM-J106H audio.primary.sc8830.so) */
#define NV_SPLIT_OFF  0x230 /* end of audio_enha_eq (0x220) + mode_name[16] (0x10) */
#define NV_PAD_BYTES  (NV_STRIDE_NEW - NV_STRIDE_OLD)

static pthread_mutex_t s_init_lock = PTHREAD_MUTEX_INITIALIZER;
static void *s_orig_handle = NULL;
static void (*s_orig_setpara)(void *para) = NULL;
static int (*s_orig_create)(void) = NULL;
static void (*s_orig_config_mixer)(void *ctl) = NULL;
static void (*s_orig_da_config_mixer)(void *ctl) = NULL;
static void (*s_orig_ad_config_mixer)(void *ctl01, void *ctl23) = NULL;
static void (*s_orig_sync_devices)(uint32_t out_dev, uint32_t in_dev) = NULL;
static int (*s_orig_profile_apply)(void) = NULL;

static void *s_aud_params_ptr = NULL;
static void *s_expanded_ptr = NULL;

static void ensure_orig_loaded(void) {
    if (s_orig_handle != NULL) return;
    pthread_mutex_lock(&s_init_lock);
    if (s_orig_handle == NULL) {
        s_orig_handle = dlopen("/system/lib/libvbeffect_orig.so", RTLD_NOW);
        if (!s_orig_handle) {
            ALOGE("dlopen /system/lib/libvbeffect_orig.so failed: %s", dlerror());
        } else {
            s_orig_setpara = (void (*)(void *))dlsym(s_orig_handle, "vb_effect_setpara");
            s_orig_create = (int (*)(void))dlsym(s_orig_handle, "create_vb_effect_params");
            s_orig_config_mixer = (void (*)(void *))dlsym(s_orig_handle, "vb_effect_config_mixer_ctl");
            s_orig_da_config_mixer = (void (*)(void *))dlsym(s_orig_handle, "vb_da_effect_config_mixer_ctl");
            s_orig_ad_config_mixer = (void (*)(void *, void *))dlsym(s_orig_handle, "vb_ad_effect_config_mixer_ctl");
            s_orig_sync_devices = (void (*)(uint32_t, uint32_t))dlsym(s_orig_handle, "vb_effect_sync_devices");
            s_orig_profile_apply = (int (*)(void))dlsym(s_orig_handle, "vb_effect_profile_apply");
            ALOGI("loaded libvbeffect_orig.so successfully");
        }
    }
    pthread_mutex_unlock(&s_init_lock);
}

static int get_mode_count(void) {
    typedef int (*mode_num_fn)(void);
    mode_num_fn fn = (mode_num_fn)dlsym(RTLD_DEFAULT, "adev_get_audiomodenum4eng");
    if (fn) {
        int n = fn();
        if (n > 0 && n <= 16) return n;
    }
    return 4;
}

static void expand_audio_para_inplace(void *base) {
    if (!base || base == s_expanded_ptr) return;
    int modes = get_mode_count();
    uint8_t *buf = (uint8_t *)base;

    /* Work backwards so source and destination never clobber unread modes */
    for (int i = modes - 1; i >= 0; i--) {
        uint8_t *src = buf + (size_t)i * NV_STRIDE_OLD;
        uint8_t *dst = buf + (size_t)i * NV_STRIDE_NEW;
        memmove(dst + NV_SPLIT_OFF + NV_PAD_BYTES,
                src + NV_SPLIT_OFF,
                NV_STRIDE_OLD - NV_SPLIT_OFF);
        memset(dst + NV_SPLIT_OFF, 0, NV_PAD_BYTES);
        memmove(dst, src, NV_SPLIT_OFF);
    }
    s_expanded_ptr = base;

    /* Log Handsfree (mode 3) key fields to confirm alignment */
    if (modes >= 4) {
        const uint8_t *hf = buf + 3 * NV_STRIDE_NEW;
        uint32_t dac_pga = 0;
        uint16_t adc_pga = 0, pa_cfg = 0;
        memcpy(&dac_pga, hf + 0x274, sizeof(dac_pga));
        memcpy(&adc_pga, hf + 0xcf6, sizeof(adc_pga));
        memcpy(&pa_cfg, hf + 0xcfa, sizeof(pa_cfg));
        ALOGI("expanded %d audio_para modes (3344->3360): Handsfree dac_pga=0x%x adc_pga=0x%x pa_cfg=0x%x",
              modes, dac_pga, adc_pga, pa_cfg);
    }
}

void vb_effect_setpara(void *para) {
    ensure_orig_loaded();
    s_aud_params_ptr = para;
    s_expanded_ptr = NULL;
    if (s_orig_setpara) {
        s_orig_setpara(para);
    }
}

int create_vb_effect_params(void) {
    ensure_orig_loaded();
    int ret = s_orig_create ? s_orig_create() : -1;
    expand_audio_para_inplace(s_aud_params_ptr);
    return ret;
}

void vb_effect_config_mixer_ctl(void *ctl) {
    ensure_orig_loaded();
    if (s_orig_config_mixer) {
        s_orig_config_mixer(ctl);
    }
}

void vb_da_effect_config_mixer_ctl(void *ctl) {
    ensure_orig_loaded();
    if (s_orig_da_config_mixer) {
        s_orig_da_config_mixer(ctl);
    }
}

void vb_ad_effect_config_mixer_ctl(void *ctl01, void *ctl23) {
    ensure_orig_loaded();
    if (s_orig_ad_config_mixer) {
        s_orig_ad_config_mixer(ctl01, ctl23);
    }
}

void vb_effect_sync_devices(uint32_t out_dev, uint32_t in_dev) {
    ensure_orig_loaded();
    if (s_orig_sync_devices) {
        s_orig_sync_devices(out_dev, in_dev);
    }
}

int vb_effect_profile_apply(void) {
    ensure_orig_loaded();
    return s_orig_profile_apply ? s_orig_profile_apply() : -1;
}

/* ---- Real Spreadtrum pcm_set_samplerate() using libtinyalsa's pcm_ioctl() ---- */

#define TINY_PCM_MMAP  0x00000001
#define TINY_PCM_NOIRQ 0x00000002

struct pcm_config_compat {
    unsigned int channels;
    unsigned int rate;
    unsigned int period_size;
    unsigned int period_count;
    int format;
    unsigned int start_threshold;
    unsigned int stop_threshold;
    unsigned int silence_threshold;
    int avail_min;
};

static inline int param_is_mask(int p) {
    return (p >= SNDRV_PCM_HW_PARAM_FIRST_MASK) && (p <= SNDRV_PCM_HW_PARAM_LAST_MASK);
}

static inline int param_is_interval(int p) {
    return (p >= SNDRV_PCM_HW_PARAM_FIRST_INTERVAL) && (p <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL);
}

static inline struct snd_mask *param_to_mask(struct snd_pcm_hw_params *p, int n) {
    return &(p->masks[n - SNDRV_PCM_HW_PARAM_FIRST_MASK]);
}

static inline struct snd_interval *param_to_interval(struct snd_pcm_hw_params *p, int n) {
    return &(p->intervals[n - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL]);
}

static void hw_param_init(struct snd_pcm_hw_params *p) {
    memset(p, 0, sizeof(*p));
    for (int n = SNDRV_PCM_HW_PARAM_FIRST_MASK; n <= SNDRV_PCM_HW_PARAM_LAST_MASK; n++) {
        struct snd_mask *m = param_to_mask(p, n);
        m->bits[0] = ~0U;
        m->bits[1] = ~0U;
    }
    for (int n = SNDRV_PCM_HW_PARAM_FIRST_INTERVAL; n <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL; n++) {
        struct snd_interval *i = param_to_interval(p, n);
        i->min = 0;
        i->max = ~0U;
    }
    p->rmask = ~0U;
    p->cmask = 0;
    p->info = ~0U;
}

static void hw_param_set_mask(struct snd_pcm_hw_params *p, int n, unsigned int bit) {
    if (bit >= SNDRV_MASK_MAX) return;
    if (param_is_mask(n)) {
        struct snd_mask *m = param_to_mask(p, n);
        m->bits[0] = 0;
        m->bits[1] = 0;
        m->bits[bit >> 5] |= (1U << (bit & 31));
    }
}

static void hw_param_set_min(struct snd_pcm_hw_params *p, int n, unsigned int val) {
    if (param_is_interval(n)) {
        struct snd_interval *i = param_to_interval(p, n);
        i->min = val;
    }
}

static void hw_param_set_int(struct snd_pcm_hw_params *p, int n, unsigned int val) {
    if (param_is_interval(n)) {
        struct snd_interval *i = param_to_interval(p, n);
        i->min = val;
        i->max = val;
        i->integer = 1;
    }
}

static unsigned int tiny_format_to_alsa(int format) {
    switch (format) {
        case 1: return SNDRV_PCM_FORMAT_S32_LE;
        case 2: return SNDRV_PCM_FORMAT_S8;
        case 3: return SNDRV_PCM_FORMAT_S24_LE;
        case 4: return SNDRV_PCM_FORMAT_S24_3LE;
        case 0:
        default: return SNDRV_PCM_FORMAT_S16_LE;
    }
}

static unsigned int tiny_format_to_bits(int format) {
    switch (format) {
        case 1:
        case 3: return 32;
        case 4: return 24;
        case 2: return 8;
        case 0:
        default: return 16;
    }
}

int pcm_set_samplerate(void *pcm, unsigned int flags,
                       struct pcm_config_compat *config,
                       unsigned short samplerate) {
    typedef int (*pcm_ioctl_fn)(void *, int, ...);
    static pcm_ioctl_fn s_pcm_ioctl = NULL;

    if (!pcm || !config || samplerate == 0) {
        return -1;
    }
    if (!s_pcm_ioctl) {
        s_pcm_ioctl = (pcm_ioctl_fn)dlsym(RTLD_DEFAULT, "pcm_ioctl");
        if (!s_pcm_ioctl) {
            ALOGE("pcm_set_samplerate: dlsym(pcm_ioctl) failed");
            return -1;
        }
    }

    struct snd_pcm_hw_params params;
    hw_param_init(&params);
    hw_param_set_mask(&params, SNDRV_PCM_HW_PARAM_FORMAT, tiny_format_to_alsa(config->format));
    hw_param_set_mask(&params, SNDRV_PCM_HW_PARAM_SUBFORMAT, SNDRV_PCM_SUBFORMAT_STD);
    hw_param_set_min(&params, SNDRV_PCM_HW_PARAM_PERIOD_SIZE, config->period_size);
    hw_param_set_int(&params, SNDRV_PCM_HW_PARAM_SAMPLE_BITS, tiny_format_to_bits(config->format));
    hw_param_set_int(&params, SNDRV_PCM_HW_PARAM_FRAME_BITS,
                     tiny_format_to_bits(config->format) * config->channels);
    hw_param_set_int(&params, SNDRV_PCM_HW_PARAM_CHANNELS, config->channels);
    hw_param_set_int(&params, SNDRV_PCM_HW_PARAM_PERIODS, config->period_count);
    hw_param_set_int(&params, SNDRV_PCM_HW_PARAM_RATE, samplerate);

    if (flags & TINY_PCM_NOIRQ) {
        if (!(flags & TINY_PCM_MMAP)) {
            return -1;
        }
        params.flags |= SNDRV_PCM_HW_PARAMS_NO_PERIOD_WAKEUP;
    }
    hw_param_set_mask(&params, SNDRV_PCM_HW_PARAM_ACCESS,
                      (flags & TINY_PCM_MMAP) ? SNDRV_PCM_ACCESS_MMAP_INTERLEAVED
                                              : SNDRV_PCM_ACCESS_RW_INTERLEAVED);

    if (s_pcm_ioctl(pcm, SNDRV_PCM_IOCTL_HW_PARAMS, &params) != 0) {
        ALOGE("pcm_set_samplerate(%u) SNDRV_PCM_IOCTL_HW_PARAMS failed: %s",
              samplerate, strerror(errno));
        return -1;
    }
    ALOGI("pcm_set_samplerate(%u) applied via HW_PARAMS", samplerate);
    return 0;
}
