#include "config.h"
#include "storage.h"

#include <string.h>

void v2m_config_defaults(V2M_Config *cfg)
{
    if (!cfg)
        return;
    strncpy(cfg->pc_ip, "192.168.1.20", sizeof(cfg->pc_ip));
    cfg->pc_ip[sizeof(cfg->pc_ip) - 1] = '\0';
    cfg->pc_port    = V2M_DEFAULT_PORT;
    cfg->grain      = V2M_DEFAULT_GRAIN;
    cfg->sample_rate = V2M_DEFAULT_RATE;
    cfg->gain       = 1.0f;
    cfg->muted      = 0;
    cfg->jitter_ms  = 96;
    cfg->http_port  = 8080;
}

void v2m_config_load(V2M_Config *cfg)
{
    v2m_config_defaults(cfg);
    if (storage_load_config(cfg) == 0)
        return;
}

int v2m_config_save(const V2M_Config *cfg)
{
    return storage_save_config(cfg);
}
