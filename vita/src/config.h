#ifndef V2M_CONFIG_H
#define V2M_CONFIG_H

#include "../../protocol/v2m_protocol.h"

typedef struct {
    char         pc_ip[16];
    unsigned int pc_port;
    int          grain;
    int          sample_rate;
    float        gain;
    int          muted;
    int          jitter_ms;
    int          http_port;
} V2M_Config;

void v2m_config_defaults(V2M_Config *cfg);
void v2m_config_load(V2M_Config *cfg);
int  v2m_config_save(const V2M_Config *cfg);

#endif /* V2M_CONFIG_H */
