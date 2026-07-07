#ifndef V2M_UI_H
#define V2M_UI_H

#include <vita2d.h>
#include "config.h"
#include "audio.h"

typedef struct {
    int      streaming;
    int      http_ok;
    const char *local_ip;
    const V2M_Config *cfg;
    const V2M_Audio *audio;
    int      audio_ok;
    int      transport_ok;
    uint32_t seq;
    uint32_t sent_ok;
    uint32_t sent_err;
} V2M_UiState;

void v2m_ui_draw(vita2d_pgf *font, const V2M_UiState *st);

#endif /* V2M_UI_H */