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
    float    peak_level;   /* niveau entree brut (avant mute) */
} V2M_Audio;

int  v2m_audio_open(V2M_Audio *a, int grain, int sample_rate);
void v2m_audio_close(V2M_Audio *a);

int  v2m_audio_read(V2M_Audio *a);

const char *v2m_audio_port_label(int port_type);

#endif /* V2M_AUDIO_H */
