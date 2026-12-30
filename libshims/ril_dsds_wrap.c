/*
 * Spreadtrum SC7727SE (SM-J106H / j1minive3g) DSDS RIL wrapper.
 *
 * Wraps proprietary /system/lib/libreference-ril_sp_orig.so to fix three
 * fatal Dual-SIM deadlocks in Samsung's Android 6.0.1 RIL blob when driven
 * by LineageOS 14.1 (Android 7.1.2):
 *
 *  1. RIL_REQUEST_GSM_SET_BROADCAST_SMS_CONFIG (90) / ACTIVATION (91):
 *     AT+CSCB hangs the modem AT channel for 50s and triggers modem asserts.
 *     Reply RIL_E_SUCCESS immediately.
 *  2. RIL_REQUEST_SET_PREFERRED_NETWORK_TYPE (73):
 *     LineageOS sends overlapping requests ~30ms apart on boot, causing two
 *     worker threads inside libreference-ril_sp.so to enter exChangeWcdmaSlot()
 *     concurrently and deadlock forever waiting on +SPMASTERCARD URC3.
 *     Since doSPTestModemBootupSeq() already configures slot 0 (WCDMA/GSM)
 *     and slot 1 (GSM only), suppress redundant calls and serialize real changes.
 *  3. RIL_REQUEST_RADIO_POWER (23):
 *     LineageOS sends duplicate RADIO_POWER(1) calls ~8ms apart, sending
 *     simultaneous AT+SFUN=4 on Channel1 and Channel2 (stalling SIM 1 for 50s).
 *     Deduplicate in-flight/same-state RADIO_POWER calls and serialize transitions.
 */

#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <time.h>
#include <unistd.h>

#ifdef __ANDROID__
#include <android/log.h>
#define RLOGI(...) __android_log_print(ANDROID_LOG_INFO, "RIL_DSDS_WRAP", __VA_ARGS__)
#define RLOGE(...) __android_log_print(ANDROID_LOG_ERROR, "RIL_DSDS_WRAP", __VA_ARGS__)
#else
#define RLOGI(...) ((void)0)
#define RLOGE(...) ((void)0)
#endif

#define RIL_E_SUCCESS 0
#define RIL_REQUEST_RADIO_POWER 23
#define RIL_REQUEST_SET_PREFERRED_NETWORK_TYPE 73
#define RIL_REQUEST_GSM_SET_BROADCAST_SMS_CONFIG 90
#define RIL_REQUEST_GSM_SMS_BROADCAST_ACTIVATION 91

typedef void *RIL_Token;
typedef void (*RIL_RequestFunc)(int request, void *data, size_t datalen, RIL_Token t);

struct RIL_Env_Compat {
    void (*OnRequestComplete)(RIL_Token t, int e, void *response, size_t responselen);
    void (*OnUnsolicitedResponse)(int unsolResponse, const void *data, size_t datalen);
    void (*RequestTimedCallback)(void (*callback)(void *), void *param, const void *relativeTime);
    void (*OnRequestAck)(RIL_Token t);
    void *extra[4];
};

/* Over-allocate trailing function pointer slots so any vendor-extended fields are preserved */
struct RIL_RadioFunctions_Compat {
    int version;
    RIL_RequestFunc onRequest;
    void *extra[14];
};

typedef const struct RIL_RadioFunctions_Compat *(*RIL_Init_Func)(
    const struct RIL_Env_Compat *env, int argc, char **argv);

static const struct RIL_Env_Compat *s_env = NULL;
static struct RIL_Env_Compat s_wrapped_env;
static const struct RIL_RadioFunctions_Compat *s_orig = NULL;
static struct RIL_RadioFunctions_Compat s_wrapped;

static int s_slot = 0;
static pthread_mutex_t s_state_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_power_cond = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t s_power_exec_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t s_nw_exec_lock = PTHREAD_MUTEX_INITIALIZER;

static int s_power_in_flight = 0;
static int s_power_target = -1;
static RIL_Token s_power_token = NULL;
static int s_power_done = 0;
static int s_power_result = -1;
static int s_last_power = -1;
static int s_last_nw_mode = 0;

static void wrapped_onRequestComplete(RIL_Token t, int e, void *response, size_t responselen) {
    s_env->OnRequestComplete(t, e, response, responselen);
    pthread_mutex_lock(&s_state_lock);
    if (s_power_in_flight && t == s_power_token) {
        s_power_done = 1;
        s_power_result = e;
        pthread_cond_broadcast(&s_power_cond);
    }
    pthread_mutex_unlock(&s_state_lock);
}

static int lock_cross_proc_power(void) {
    int fd = open("/data/misc/radio/.ril_power.lock", O_CREAT | O_RDWR, 0660);
    if (fd < 0) {
        fd = open("/dev/socket/.ril_power.lock", O_CREAT | O_RDWR, 0660);
    }
    if (fd >= 0) {
        flock(fd, LOCK_EX);
    }
    return fd;
}

static void unlock_cross_proc_power(int fd) {
    if (fd >= 0) {
        flock(fd, LOCK_UN);
        close(fd);
    }
}

static void wrapped_onRequest(int request, void *data, size_t datalen, RIL_Token t) {
    if (request == RIL_REQUEST_GSM_SET_BROADCAST_SMS_CONFIG ||
        request == RIL_REQUEST_GSM_SMS_BROADCAST_ACTIVATION) {
        RLOGI("[slot %d] stubbing cell broadcast request %d -> SUCCESS", s_slot, request);
        s_env->OnRequestComplete(t, RIL_E_SUCCESS, NULL, 0);
        return;
    }

    if (request == RIL_REQUEST_SET_PREFERRED_NETWORK_TYPE) {
        int mode = (data != NULL && datalen >= sizeof(int)) ? *(const int *)data : -1;
        pthread_mutex_lock(&s_state_lock);
        if (s_slot == 1) {
            /* SIM 2 on SC7727SE is GSM-only; never trigger exChangeWcdmaSlot() from slot 1 */
            pthread_mutex_unlock(&s_state_lock);
            RLOGI("[slot 1] skipping SET_PREFERRED_NETWORK_TYPE(%d) (sim2 GSM-only)", mode);
            s_env->OnRequestComplete(t, RIL_E_SUCCESS, NULL, 0);
            return;
        }
        if (mode == s_last_nw_mode || mode < 0) {
            pthread_mutex_unlock(&s_state_lock);
            RLOGI("[slot %d] skipping redundant SET_PREFERRED_NETWORK_TYPE(%d)", s_slot, mode);
            s_env->OnRequestComplete(t, RIL_E_SUCCESS, NULL, 0);
            return;
        }
        s_last_nw_mode = mode;
        pthread_mutex_unlock(&s_state_lock);

        RLOGI("[slot %d] forwarding serialized SET_PREFERRED_NETWORK_TYPE(%d)", s_slot, mode);
        pthread_mutex_lock(&s_nw_exec_lock);
        s_orig->onRequest(request, data, datalen, t);
        pthread_mutex_unlock(&s_nw_exec_lock);
        return;
    }

    if (request == RIL_REQUEST_RADIO_POWER) {
        int on = (data != NULL && datalen >= sizeof(int)) ? *(const int *)data : -1;
        pthread_mutex_lock(&s_state_lock);
        if (on >= 0 && ((s_power_in_flight && s_power_target == on) ||
                        (!s_power_in_flight && s_last_power == on && on == 1))) {
            pthread_mutex_unlock(&s_state_lock);
            RLOGI("[slot %d] skipping duplicate RADIO_POWER(%d)", s_slot, on);
            s_env->OnRequestComplete(t, RIL_E_SUCCESS, NULL, 0);
            return;
        }
        s_power_in_flight = 1;
        s_power_target = on;
        s_power_token = t;
        s_power_done = 0;
        s_power_result = -1;
        pthread_mutex_unlock(&s_state_lock);

        pthread_mutex_lock(&s_power_exec_lock);
        int lock_fd = lock_cross_proc_power();
        RLOGI("[slot %d] acquired cross-proc power lock, forwarding RADIO_POWER(%d)", s_slot, on);
        s_orig->onRequest(request, data, datalen, t);

        /* Wait until libreference-ril_sp_orig finishes AT+SFUN (it runs on a worker thread) */
        pthread_mutex_lock(&s_state_lock);
        if (!s_power_done) {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_sec += 15;
            while (!s_power_done) {
                int rc = pthread_cond_timedwait(&s_power_cond, &s_state_lock, &ts);
                if (rc != 0) {
                    break;
                }
            }
        }
        int done = s_power_done;
        int res = s_power_result;
        pthread_mutex_unlock(&s_state_lock);

        RLOGI("[slot %d] RADIO_POWER(%d) finished (done=%d, err=%d)", s_slot, on, done, res);
        if (on == 1) {
            /* Give Spreadtrum CP 500ms to settle before the other slot runs AT+SFUN=4 */
            usleep(500000);
        }
        unlock_cross_proc_power(lock_fd);
        pthread_mutex_unlock(&s_power_exec_lock);

        pthread_mutex_lock(&s_state_lock);
        s_power_in_flight = 0;
        s_power_token = NULL;
        if (done && res == RIL_E_SUCCESS) {
            s_last_power = on;
        } else if (on == 0) {
            s_last_power = 0;
        } else {
            s_last_power = -1;
        }
        pthread_mutex_unlock(&s_state_lock);
        return;
    }

    s_orig->onRequest(request, data, datalen, t);
}

const struct RIL_RadioFunctions_Compat *RIL_Init(
    const struct RIL_Env_Compat *env, int argc, char **argv) {
    for (int i = 0; i + 1 < argc; i++) {
        if (strcmp(argv[i], "-n") == 0) {
            s_slot = atoi(argv[i + 1]);
        }
    }
    s_last_nw_mode = (s_slot == 1) ? 1 : 0;
    s_env = env;
    memcpy(&s_wrapped_env, env, sizeof(s_wrapped_env));
    s_wrapped_env.OnRequestComplete = wrapped_onRequestComplete;

    const char *orig_path = "/system/lib/libreference-ril_sp_orig.so";
    if (access(orig_path, R_OK) != 0) {
        orig_path = "/system/lib/libreference-ril_sp.so";
    }
    void *handle = dlopen(orig_path, RTLD_NOW);
    if (!handle) {
        RLOGE("dlopen %s failed: %s", orig_path, dlerror());
        return NULL;
    }
    RIL_Init_Func orig_init = (RIL_Init_Func)dlsym(handle, "RIL_Init");
    if (!orig_init) {
        RLOGE("dlsym RIL_Init failed: %s", dlerror());
        return NULL;
    }

    s_orig = orig_init(&s_wrapped_env, argc, argv);
    if (!s_orig) {
        RLOGE("orig RIL_Init returned NULL");
        return NULL;
    }

    memcpy(&s_wrapped, s_orig, sizeof(s_wrapped));
    s_wrapped.onRequest = wrapped_onRequest;
    RLOGI("[slot %d] initialized DSDS wrapper v2 (orig version=%d, default_nw=%d)",
          s_slot, s_orig->version, s_last_nw_mode);
    return &s_wrapped;
}
