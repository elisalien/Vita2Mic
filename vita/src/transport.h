#ifndef V2M_TRANSPORT_H
#define V2M_TRANSPORT_H

#include <stdint.h>
#include "../../protocol/v2m_protocol.h"

typedef enum {
    V2M_TRANSPORT_WIFI = 0,
    V2M_TRANSPORT_USB  = 1
} V2M_TransportKind;

typedef struct {
    V2M_TransportKind kind;
    const char       *pc_ip;
    uint16_t          pc_port;
} V2M_TransportConfig;

typedef struct V2M_Transport {
    int  (*init)(struct V2M_Transport *self, const V2M_TransportConfig *cfg);
    int  (*send_audio)(struct V2M_Transport *self,
                       const int16_t *samples, uint16_t sample_count,
                       uint32_t seq, uint64_t timestamp_us, int muted);
    int  (*send_hello)(struct V2M_Transport *self, uint16_t rate,
                       uint8_t ch, uint8_t bits, uint8_t codec);
    int  (*send_bye)(struct V2M_Transport *self);
    void (*shutdown)(struct V2M_Transport *self);
    void *impl;
} V2M_Transport;

int v2m_transport_create(V2M_Transport *out, const V2M_TransportConfig *cfg);
int v2m_transport_wifi_bind(V2M_Transport *t);

#endif /* V2M_TRANSPORT_H */
