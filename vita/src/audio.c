#include "audio.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <psp2/audioin.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/rtc.h>

static uint64_t now_us(void)
{
    SceRtcTick tick;
    sceRtcGetCurrentTick(&tick);
    return tick.tick;
}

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
    return level > 1.0f ? 1.0f : level;
}

const char *v2m_audio_port_label(int port_type)
{
    if (port_type == SCE_AUDIO_IN_PORT_TYPE_RAW)
        return "RAW";
    return "VOICE";
}

int v2m_audio_poll_hw_status(V2M_Audio *a)
{
    if (!a)
        return -1;
    /* Param 1 = SCE_AUDIO_IN_GETSTATUS_MUTE (seul valeur valide). */
    int st = sceAudioInGetStatus(SCE_AUDIO_IN_GETSTATUS_MUTE);
    /* 0 = actif, 1 = coupe via menu rapide PS ("Desactiver le micro"). */
    a->hw_disabled = (st == 1);
    return st;
}

static int open_voice_port(V2M_Audio *a, int grain, int sample_rate)
{
    int port = sceAudioInOpenPort(SCE_AUDIO_IN_PORT_TYPE_VOICE,
                                   grain, sample_rate,
                                   SCE_AUDIO_IN_PARAM_FORMAT_S16_MONO);
    if (port < 0)
        return port;

    a->port = port;
    a->port_type = SCE_AUDIO_IN_PORT_TYPE_VOICE;
    a->grain = grain;
    a->buffer_samples = grain;
    a->period_us = (uint64_t)grain * 1000000ULL / (uint64_t)sample_rate;

    /* Sample officiel vitasdk : attendre 2 s avant la premiere lecture. */
    sceKernelDelayThread(2 * 1000000);

    for (int i = 0; i < 4; ++i)
        sceAudioInInput(port, a->buffer);

    a->warmed_up = 1;
    a->last_read_us = now_us();
    v2m_audio_poll_hw_status(a);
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

    /* Grain 256 est le reference vitasdk/samples/microphone. */
    int g = grain > 0 ? grain : 256;
    if (g != 256 && g != 512)
        g = 256;

    int samples = g;
    a->buffer = (int16_t *)malloc((size_t)samples * sizeof(int16_t));
    if (!a->buffer)
        return -2;
    memset(a->buffer, 0, (size_t)samples * sizeof(int16_t));
    a->buffer_samples = g;

    int ret = open_voice_port(a, g, a->sample_rate);
    if (ret == 0)
        return 0;

    a->open_error = ret;

    /* Repli RAW / 256 comme dans vitaMicrophone. */
    if (a->port >= 0) {
        sceAudioInReleasePort(a->port);
        a->port = -1;
    }

    g = 256;
    a->buffer_samples = g;
    a->period_us = (uint64_t)g * 1000000ULL / (uint64_t)a->sample_rate;

    ret = sceAudioInOpenPort(SCE_AUDIO_IN_PORT_TYPE_RAW, g, a->sample_rate,
                             SCE_AUDIO_IN_PARAM_FORMAT_S16_MONO);
    if (ret < 0) {
        a->open_error = ret;
        free(a->buffer);
        a->buffer = NULL;
        return ret;
    }

    a->port = ret;
    a->port_type = SCE_AUDIO_IN_PORT_TYPE_RAW;
    a->grain = g;
    sceKernelDelayThread(2 * 1000000);
    for (int i = 0; i < 4; ++i)
        sceAudioInInput(a->port, a->buffer);
    a->warmed_up = 1;
    a->last_read_us = now_us();
    v2m_audio_poll_hw_status(a);
    return 0;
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
    if (!a || a->port < 0 || !a->buffer || !a->warmed_up)
        return -1;

    uint64_t t = now_us();
    if (a->last_read_us > 0 && (t - a->last_read_us) < a->period_us)
        return 0;

    int ret = sceAudioInInput(a->port, a->buffer);
    a->last_read_us = t;

    if (ret == (int)SCE_AUDIO_IN_ERROR_BUSY) {
        a->read_busy++;
        return 0;
    }
    if (ret < 0) {
        a->last_read_error = ret;
        a->read_errors++;
        return ret;
    }

    a->reads_ok++;
    a->last_read_error = 0;

    int16_t raw[512];
    int count = a->buffer_samples;
    if (count > 512) count = 512;
    memcpy(raw, a->buffer, (size_t)count * sizeof(int16_t));

    a->peak_level = compute_peak(raw, count);

    if (a->gain != 1.0f) {
        for (int i = 0; i < a->buffer_samples; ++i) {
            float s = (float)raw[i] * a->gain;
            if (s > 32767.0f) s = 32767.0f;
            if (s < -32768.0f) s = -32768.0f;
            a->buffer[i] = (int16_t)s;
        }
    }

    if (a->muted)
        memset(a->buffer, 0, (size_t)a->buffer_samples * sizeof(int16_t));

    return 0;
}
