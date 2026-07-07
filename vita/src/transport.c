#include "transport.h"

#include <string.h>

int v2m_transport_create(V2M_Transport *out, const V2M_TransportConfig *cfg)
{
    if (!out || !cfg)
        return -1;

    memset(out, 0, sizeof(*out));
    if (cfg->kind == V2M_TRANSPORT_WIFI)
        return v2m_transport_wifi_bind(out);
    return -2;
}
