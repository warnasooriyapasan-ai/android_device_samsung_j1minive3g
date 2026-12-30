/*
 * Audio HAL compatibility shim for stock SM-J106H (Android 6.0.1)
 * audio.primary.sc8830.so and libsamsungRecord.so running on LineageOS 14.1.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sound/asound.h>

#ifdef __ANDROID__
#include <android/log.h>
#define SHIM_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SECAUDIO_SHIM", __VA_ARGS__)
#define SHIM_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "SECAUDIO_SHIM", __VA_ARGS__)
#else
#define SHIM_LOGI(...) ((void)0)
#define SHIM_LOGE(...) ((void)0)
#endif

static char g_audio_info_singleton[256];
static char g_audio_data_path[256];

void *_ZN7android9AudioInfo11GetInstanceEv(void) {
    return (void *)g_audio_info_singleton;
}

char *_ZN7android9AudioInfo16GetAudioDataPathEPc(void *self, char *filename) {
    (void)self;
    if (!filename || !filename[0]) {
        strcpy(g_audio_data_path, "/system/etc/");
        return g_audio_data_path;
    }
    if (filename[0] == '/') {
        snprintf(g_audio_data_path, sizeof(g_audio_data_path), "%s", filename);
    } else {
        snprintf(g_audio_data_path, sizeof(g_audio_data_path), "/system/etc/%s", filename);
    }
    return g_audio_data_path;
}

/* Android 7.1 libmedia.so target symbols */
extern int _ZN7android10AudioTrack3setE19audio_stream_type_tj14audio_format_tjj20audio_output_flags_tPFviPvS4_ES4_iRKNS_2spINS_7IMemoryEEEb15audio_session_tNS0_13transfer_typeEPK20audio_offload_info_tiiPK18audio_attributes_tbf(
    void *self, int a1, uint32_t a2, int a3, uint32_t a4, uint32_t a5, int a6,
    void *a7, void *a8, int a9, const void *a10, int a11, int a12, int a13,
    const void *a14, int a15, int a16, const void *a17, int a18, float maxSpeed);

int _ZN7android10AudioTrack3setE19audio_stream_type_tj14audio_format_tjj20audio_output_flags_tPFviPvS4_ES4_jRKNS_2spINS_7IMemoryEEEbiNS0_13transfer_typeEPK20audio_offload_info_tiiPK18audio_attributes_tb(
    void *self, int a1, uint32_t a2, int a3, uint32_t a4, uint32_t a5, int a6,
    void *a7, void *a8, uint32_t a9, const void *a10, int a11, int a12, int a13,
    const void *a14, int a15, int a16, const void *a17, int a18) {
    return _ZN7android10AudioTrack3setE19audio_stream_type_tj14audio_format_tjj20audio_output_flags_tPFviPvS4_ES4_iRKNS_2spINS_7IMemoryEEEb15audio_session_tNS0_13transfer_typeEPK20audio_offload_info_tiiPK18audio_attributes_tbf(
        self, a1, a2, a3, a4, a5, a6, a7, a8, (int)a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, 1.0f);
}

extern int _ZN7android11AudioRecord3setE14audio_source_tj14audio_format_tjjPFviPvS3_ES3_jb15audio_session_tNS0_13transfer_typeE19audio_input_flags_tiiPK18audio_attributes_t(
    void *self, int a1, uint32_t a2, int a3, uint32_t a4, uint32_t a5,
    void *a6, void *a7, uint32_t a8, int a9, int a10, int a11, int a12, int a13, int a14, const void *a15);

int _ZN7android11AudioRecord3setE14audio_source_tj14audio_format_tjjPFviPvS3_ES3_jbiNS0_13transfer_typeE19audio_input_flags_tiiPK18audio_attributes_t(
    void *self, int a1, uint32_t a2, int a3, uint32_t a4, uint32_t a5,
    void *a6, void *a7, uint32_t a8, int a9, int a10, int a11, int a12, int a13, int a14, const void *a15) {
    return _ZN7android11AudioRecord3setE14audio_source_tj14audio_format_tjjPFviPvS3_ES3_jb15audio_session_tNS0_13transfer_typeE19audio_input_flags_tiiPK18audio_attributes_t(
        self, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15);
}

extern int _ZN7android11AudioRecord5startENS_11AudioSystem12sync_event_tE15audio_session_t(
    void *self, int syncEvent, int triggerSession);

int _ZN7android11AudioRecord5startENS_11AudioSystem12sync_event_tEi(
    void *self, int syncEvent, int triggerSession) {
    return _ZN7android11AudioRecord5startENS_11AudioSystem12sync_event_tE15audio_session_t(
        self, syncEvent, triggerSession);
}

/*
 * AUDIO_TOTAL_T stride adapter (3344 -> 3360 bytes/mode) when loaded via
 * TARGET_LD_SHIM_LIBS for /system/lib/hw/audio.primary.sc8830.so.
 */
#define NV_STRIDE_OLD 3344
#define NV_STRIDE_NEW 3360
#define NV_SPLIT_OFF  0x230
#define NV_PAD_BYTES  (NV_STRIDE_NEW - NV_STRIDE_OLD)

static void *s_aud_params_ptr = NULL;
static void *s_expanded_ptr = NULL;

void vb_effect_setpara(void *para) {
    typedef void (*fn_t)(void *);
    fn_t next = (fn_t)dlsym(RTLD_NEXT, "vb_effect_setpara");
    s_aud_params_ptr = para;
    s_expanded_ptr = NULL;
    if (next) next(para);
}

int create_vb_effect_params(void) {
    typedef int (*fn_t)(void);
    typedef int (*mode_num_fn)(void);
    fn_t next = (fn_t)dlsym(RTLD_NEXT, "create_vb_effect_params");
    int ret = next ? next() : -1;

    if (s_aud_params_ptr && s_aud_params_ptr != s_expanded_ptr) {
        int modes = 4;
        mode_num_fn mfn = (mode_num_fn)dlsym(RTLD_DEFAULT, "adev_get_audiomodenum4eng");
        if (mfn) {
            int n = mfn();
            if (n > 0 && n <= 16) modes = n;
        }
        uint8_t *buf = (uint8_t *)s_aud_params_ptr;
        for (int i = modes - 1; i >= 0; i--) {
            uint8_t *src = buf + (size_t)i * NV_STRIDE_OLD;
            uint8_t *dst = buf + (size_t)i * NV_STRIDE_NEW;
            memmove(dst + NV_SPLIT_OFF + NV_PAD_BYTES,
                    src + NV_SPLIT_OFF,
                    NV_STRIDE_OLD - NV_SPLIT_OFF);
            memset(dst + NV_SPLIT_OFF, 0, NV_PAD_BYTES);
            memmove(dst, src, NV_SPLIT_OFF);
        }
        s_expanded_ptr = s_aud_params_ptr;
        SHIM_LOGI("expanded %d audio_para modes (3344->3360)", modes);
    }
    return ret;
}

/* Real Spreadtrum pcm_set_samplerate() using libtinyalsa's pcm_ioctl() */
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

static void hw_param_init(struct snd_pcm_hw_params *p) {
    memset(p, 0, sizeof(*p));
    for (int n = SNDRV_PCM_HW_PARAM_FIRST_MASK; n <= SNDRV_PCM_HW_PARAM_LAST_MASK; n++) {
        struct snd_mask *m = &(p->masks[n - SNDRV_PCM_HW_PARAM_FIRST_MASK]);
        m->bits[0] = ~0U;
        m->bits[1] = ~0U;
    }
    for (int n = SNDRV_PCM_HW_PARAM_FIRST_INTERVAL; n <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL; n++) {
        struct snd_interval *i = &(p->intervals[n - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL]);
        i->min = 0;
        i->max = ~0U;
    }
    p->rmask = ~0U;
    p->cmask = 0;
    p->info = ~0U;
}

static void hw_param_set_mask(struct snd_pcm_hw_params *p, int n, unsigned int bit) {
    if (bit >= SNDRV_MASK_MAX || !param_is_mask(n)) return;
    struct snd_mask *m = &(p->masks[n - SNDRV_PCM_HW_PARAM_FIRST_MASK]);
    m->bits[0] = 0;
    m->bits[1] = 0;
    m->bits[bit >> 5] |= (1U << (bit & 31));
}

static void hw_param_set_min(struct snd_pcm_hw_params *p, int n, unsigned int val) {
    if (!param_is_interval(n)) return;
    p->intervals[n - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].min = val;
}

static void hw_param_set_int(struct snd_pcm_hw_params *p, int n, unsigned int val) {
    if (!param_is_interval(n)) return;
    struct snd_interval *i = &(p->intervals[n - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL]);
    i->min = val;
    i->max = val;
    i->integer = 1;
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

    if (!pcm || !config || samplerate == 0) return -1;
    if (!s_pcm_ioctl) {
        s_pcm_ioctl = (pcm_ioctl_fn)dlsym(RTLD_DEFAULT, "pcm_ioctl");
        if (!s_pcm_ioctl) return -1;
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
        if (!(flags & TINY_PCM_MMAP)) return -1;
        params.flags |= SNDRV_PCM_HW_PARAMS_NO_PERIOD_WAKEUP;
    }
    hw_param_set_mask(&params, SNDRV_PCM_HW_PARAM_ACCESS,
                      (flags & TINY_PCM_MMAP) ? SNDRV_PCM_ACCESS_MMAP_INTERLEAVED
                                              : SNDRV_PCM_ACCESS_RW_INTERLEAVED);

    if (s_pcm_ioctl(pcm, SNDRV_PCM_IOCTL_HW_PARAMS, &params) != 0) {
        SHIM_LOGE("pcm_set_samplerate(%u) failed: %s", samplerate, strerror(errno));
        return -1;
    }
    return 0;
}
