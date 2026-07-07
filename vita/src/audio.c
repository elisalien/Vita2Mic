#include "audio.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <psp2/audioin.h>
#include <psp2/kernel/threadmgr.h>

typedef struct {
    int port_type;
    int grain;
} AudioProfile;

static const AudioProfile k_profiles[] = {
    { SCE_AUDIO_IN_PORT_TYPE_VOICE, 512 },
    { SCE_AUDIO_IN_PORT_TYPE_VOICE, 256 },
    { SCE_AUDIO_IN_PORT_TYPE_RAW,   256 },
};

static float compute_peak(const int16_t *samples, int count)
{
    if (!samples || count <= 0)
        return 0.0f;

    int peak = 0;
    for (int i = 0; i < count; ++i) {
        int v = samples[i];
        if (v < 0) v = -v;
        if (v > peak) peak = v;
    }
    float level = (float)peak / 32768.0f;
    if (level > 1.0f) level = 1.0f;
    return level;
}

const char *v2m_audio_port_label(int port_type)
{
    if (port_type == SCE_AUDIO_IN_PORT_TYPE_RAW)
        return "RAW";
    return "VOICE";
}

static int try_open_port(V2M_Audio *a, int port_type, int grain, int sample_rate)
{
    sceAudioInGetAdopt(port_type);

    int port = sceAudioInOpenPort(port_type, grain, sample_rate,
                                  SCE_AUDIO_IN_PARAM_FORMAT_S16_MONO);
    if (port < 0)
        return port;

    a->port       = port;
    a->port_type  = port_type;
    a->grain      = grain;
    a->buffer_samples = grain;

    /* Laisser le driver s'initialiser puis vider les premiers buffers. */
    sceKernelDelayThread(300 * 1000);
    for (int i = 0; i < 8; ++i)
        sceAudioInInput(port, a->buffer);

    return 0;
}

int v2m_audio_open(V2M_Audio *a, int grain, int sample_rate)
{
    if (!a)
        return -1;

    memset(a, 0, sizeof(*a));
    a->port = -1;
    a->sample_rate = sample_rate > 0 ? sample_rate : 16000;
    a->channels = 1;
    a->bits = 16;
    a->gain = 1.0f;

    int want_grain = grain > 0 ? grain : 512;
    int last_err = SCE_AUDIO_IN_ERROR_FATAL;

    for (size_t i = 0; i < sizeof(k_profiles) / sizeof(k_profiles[0]); ++i) {
        const AudioProfile *p = &k_profiles[i];
        if (want_grain != p->grain && i == 0) {
            /* Essayer d'abord le grain demande en VOICE. */
            a->grain = want_grain;
            a->buffer_samples = want_grain;
            a->buffer = (int16_t *)malloc((size_t)want_grain * sizeof(int16_t));
            if (!a->buffer)
                return -2;
            last_err = try_open_port(a, SCE_AUDIO_IN_PORT_TYPE_VOICE,
                                     want_grain, a->sample_rate);
            if (last_err == 0)
                return 0;
            free(a->buffer);
            a->buffer = NULL;
            a->port = -1;
        }

        a->grain = p->grain;
        a->buffer_samples = p->grain;
        a->buffer = (int16_t *)malloc((size_t)p->grain * sizeof(int16_t));
        if (!a->buffer)
            return -2;

        last_err = try_open_port(a, p->port_type, p->grain, a->sample_rate);
        if (last_err == 0)
            return 0;

        free(a->buffer);
        a->buffer = NULL;
        a->port = -1;
    }

    a->open_error = last_err;
    return last_err;
}

void v2m_audio_close(V2M_Audio *a)
{
    if (!a)
        return;
    if (a->port >= 0) {
        sceAudioInReleasePort(a->port);
        a->port = -1;
    }
    free(a->buffer);
    a->buffer = NULL;
}

int v2m_audio_read(V2M_Audio *a)
{
    if (!a || a->port < 0 || !a->buffer)
        return -1;

    int16_t raw[512];
    int count = a->buffer_samples;
    if (count > 512) count = 512;

    int ret = sceAudioInInput(a->port, raw);
    if (ret < 0) {
        a->last_read_error = ret;
        a->read_errors++;
        return ret;
    }

    a->reads_ok++;
    a->last_read_error = 0;
    a->peak_level = compute_peak(raw, count);

    for (int i = 0; i < a->buffer_samples; ++i) {
        float s = (float)raw[i];
        if (a->gain != 1.0f)
            s *= a->gain;
        if (s > 32767.0f) s = 32767.0f;
        if (s < -32768.0f) s = -32768.0f;
        a->buffer[i] = (int16_t)s;
    }

    if (a->muted)
        memset(a->buffer, 0, (size_t)a->buffer_samples * sizeof(int16_t));

    return 0;
}
