/*
 * Audio HAL compatibility shim for stock SM-J106H (Android 6.0.1)
 * audio.primary.sc8830.so and libsamsungRecord.so running on LineageOS 14.1.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

int pcm_set_samplerate(void *pcm, unsigned int flags, void *config, unsigned short samplerate) {
    (void)pcm; (void)flags; (void)config; (void)samplerate;
    return 0;
}
