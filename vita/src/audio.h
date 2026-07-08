#ifndef V2M_AUDIO_H
#define V2M_AUDIO_H

#include <stdint.h>

typedef struct {
    int      port;
    int      port_type;
    int      grain;
    int      sample_rate;
    int      channels;
    int      bits;
    int16_t *buffer;
    int      buffer_samples;
    float    gain;
    int      muted;
    int      open_error;
    int      last_read_error;
    uint32_t reads_ok;
    uint32_t read_errors;
    uint32_t read_busy;
    float    peak_level;
    int      hw_disabled;     /* sceAudioInGetStatus(1) : micro coupe au niveau OS */
    int      warmed_up;
    uint64_t last_read_us;
    uint64_t period_us;
} V2M_Audio;

int  v2m_audio_open(V2M_Audio *a, int grain, int sample_rate);
void v2m_audio_close(V2M_Audio *a);
int  v2m_audio_read(V2M_Audio *a);
int  v2m_audio_poll_hw_status(V2M_Audio *a);

const char *v2m_audio_port_label(int port_type);

#endif /* V2M_AUDIO_H */
