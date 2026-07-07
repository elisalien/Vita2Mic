#include "transport.h"

#include <string.h>
#include <psp2/net/net.h>

typedef struct {
    int              sock;
    SceNetSockaddrIn dest;
    uint8_t          pkt[sizeof(V2M_PacketHeader) + V2M_MAX_PAYLOAD];
} WifiImpl;

static WifiImpl g_wifi;

static int send_packet(WifiImpl *w, const V2M_PacketHeader *hdr,
                       const void *payload, uint16_t payload_size)
{
    if (!w || w->sock < 0 || !hdr)
        return -1;

    memcpy(w->pkt, hdr, sizeof(V2M_PacketHeader));
    if (payload && payload_size > 0)
        memcpy(w->pkt + sizeof(V2M_PacketHeader), payload, payload_size);

    int total = (int)(sizeof(V2M_PacketHeader) + payload_size);
    int sent = sceNetSendto(w->sock, w->pkt, total, 0,
                            (SceNetSockaddr *)&w->dest, sizeof(w->dest));
    return (sent == total) ? 0 : -2;
}

static int wifi_init(V2M_Transport *self, const V2M_TransportConfig *cfg)
{
    WifiImpl *w = &g_wifi;
    memset(w, 0, sizeof(*w));

    w->sock = sceNetSocket("v2m_udp", SCE_NET_AF_INET,
                           SCE_NET_SOCK_DGRAM, SCE_NET_IPPROTO_UDP);
    if (w->sock < 0)
        return -1;

    int sndbuf = 256 * 1024;
    sceNetSetsockopt(w->sock, SCE_NET_SOL_SOCKET, SCE_NET_SO_SNDBUF,
                     &sndbuf, sizeof(sndbuf));

    memset(&w->dest, 0, sizeof(w->dest));
    w->dest.sin_family = SCE_NET_AF_INET;
    w->dest.sin_port   = sceNetHtons(cfg->pc_port ? cfg->pc_port
                                                    : V2M_DEFAULT_PORT);
    if (sceNetInetPton(SCE_NET_AF_INET, cfg->pc_ip,
                       &w->dest.sin_addr) <= 0) {
        sceNetSocketClose(w->sock);
        w->sock = -1;
        return -2;
    }

    self->impl = w;
    return 0;
}

static int wifi_send_audio(V2M_Transport *self,
                           const int16_t *samples, uint16_t sample_count,
                           uint32_t seq, uint64_t timestamp_us, int muted)
{
    WifiImpl *w = (WifiImpl *)self->impl;
    if (!w || w->sock < 0 || !samples || sample_count == 0)
        return -1;

    uint16_t payload_size = (uint16_t)(sample_count * sizeof(int16_t));
    if (payload_size > V2M_MAX_PAYLOAD)
        return -3;

    V2M_PacketHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic        = V2M_MAGIC;
    hdr.version      = V2M_VERSION;
    hdr.packet_type  = V2M_PKT_AUDIO;
    hdr.codec        = V2M_CODEC_PCM_S16LE;
    hdr.flags        = muted ? 1u : 0u;
    hdr.seq          = seq;
    hdr.sample_rate  = V2M_DEFAULT_RATE;
    hdr.channels     = V2M_DEFAULT_CH;
    hdr.bits         = V2M_DEFAULT_BITS;
    hdr.sample_count = sample_count;
    hdr.frag_size    = payload_size;
    hdr.timestamp_us = timestamp_us;

    return send_packet(w, &hdr, samples, payload_size);
}

static int wifi_send_hello(V2M_Transport *self, uint16_t rate,
                           uint8_t ch, uint8_t bits, uint8_t codec)
{
    WifiImpl *w = (WifiImpl *)self->impl;
    if (!w || w->sock < 0)
        return -1;

    V2M_HelloBody body;
    body.sample_rate = rate;
    body.channels    = ch;
    body.bits        = bits;
    body.codec       = codec;
    memset(body.reserved, 0, sizeof(body.reserved));

    V2M_PacketHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic        = V2M_MAGIC;
    hdr.version      = V2M_VERSION;
    hdr.packet_type  = V2M_PKT_HELLO;
    hdr.codec        = codec;
    hdr.sample_rate  = rate;
    hdr.channels     = ch;
    hdr.bits         = bits;
    hdr.frag_size    = (uint16_t)sizeof(body);

    return send_packet(w, &hdr, &body, (uint16_t)sizeof(body));
}

static int wifi_send_bye(V2M_Transport *self)
{
    WifiImpl *w = (WifiImpl *)self->impl;
    if (!w || w->sock < 0)
        return -1;

    V2M_PacketHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic       = V2M_MAGIC;
    hdr.version     = V2M_VERSION;
    hdr.packet_type = V2M_PKT_BYE;
    return send_packet(w, &hdr, NULL, 0);
}

static void wifi_shutdown(V2M_Transport *self)
{
    WifiImpl *w = (WifiImpl *)self->impl;
    if (w && w->sock >= 0) {
        sceNetSocketClose(w->sock);
        w->sock = -1;
    }
    self->impl = NULL;
}

int v2m_transport_wifi_bind(V2M_Transport *t)
{
    t->init       = wifi_init;
    t->send_audio = wifi_send_audio;
    t->send_hello = wifi_send_hello;
    t->send_bye   = wifi_send_bye;
    t->shutdown   = wifi_shutdown;
    t->impl       = NULL;
    return 0;
}
