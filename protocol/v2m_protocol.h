/*
 * Vita2MIC - Protocole reseau partage (Vita <-> PC)
 * --------------------------------------------------
 * Header inclus des deux cotes (app Vita en C et recepteur PC en C++).
 * Transmet des chunks PCM micro decoupes en datagrammes UDP.
 *
 * Design :
 *   - Chaque chunk audio tient dans un seul datagramme (512 samples = 1024 B).
 *   - Le recepteur reassemble via seq croissant et detecte les pertes.
 *   - Tout est little-endian (Vita ARM et PC x86).
 */

#ifndef V2M_PROTOCOL_H
#define V2M_PROTOCOL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Magic "V2M1" (Vita2MIC v1). */
#define V2M_MAGIC          0x314D3256u  /* 'V','2','M','1' en little-endian */
#define V2M_VERSION        1

/* Taille max payload PCM par datagramme (MTU-safe). */
#define V2M_MAX_PAYLOAD    1200

/* Port UDP par defaut du recepteur PC. */
#define V2M_DEFAULT_PORT   9011

/* Grain capture Vita par defaut (samples). */
#define V2M_DEFAULT_GRAIN  256
#define V2M_DEFAULT_RATE   16000
#define V2M_DEFAULT_BITS   16
#define V2M_DEFAULT_CH     1

typedef enum {
    V2M_PKT_AUDIO = 0,  /* chunk PCM                                    */
    V2M_PKT_HELLO = 1,  /* debut session (sample_rate, channels, etc.)  */
    V2M_PKT_BYE   = 2,  /* fin session                                  */
    V2M_PKT_PING  = 3,  /* mesure latence RTT                           */
    V2M_PKT_PONG  = 4   /* reponse ping                                 */
} V2M_PacketType;

typedef enum {
    V2M_CODEC_PCM_S16LE = 0
} V2M_Codec;

#pragma pack(push, 1)

/*
 * Header present en tete de CHAQUE datagramme.
 * Taille fixe = 32 octets, suivi du payload PCM (frag_size octets).
 */
typedef struct {
    uint32_t magic;         /* V2M_MAGIC                                      */
    uint8_t  version;       /* V2M_VERSION                                    */
    uint8_t  packet_type;   /* V2M_PacketType                                 */
    uint8_t  codec;         /* V2M_Codec                                      */
    uint8_t  flags;         /* bit0=mute, reste reserve                       */

    uint32_t seq;           /* numero de paquet croissant                     */
    uint16_t sample_rate;   /* ex. 16000                                      */
    uint8_t  channels;      /* ex. 1                                          */
    uint8_t  bits;          /* ex. 16                                         */

    uint16_t sample_count;  /* samples dans ce paquet (ex. 512)               */
    uint16_t frag_size;     /* taille payload PCM (octets)                    */

    uint32_t reserved;      /* alignement / usage futur (0)                   */
    uint64_t timestamp_us;  /* horodatage capture cote Vita                   */
} V2M_PacketHeader;

/* Corps HELLO (apres header, sans payload audio). */
typedef struct {
    uint16_t sample_rate;
    uint8_t  channels;
    uint8_t  bits;
    uint8_t  codec;
    uint8_t  reserved[3];
} V2M_HelloBody;

#pragma pack(pop)

typedef char v2m_static_assert_header_size[
    (sizeof(V2M_PacketHeader) == 32) ? 1 : -1];

static inline uint32_t v2m_pcm_bytes(uint16_t sample_count, uint8_t bits,
                                     uint8_t channels)
{
    return (uint32_t)sample_count * (uint32_t)channels * ((uint32_t)bits / 8u);
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* V2M_PROTOCOL_H */
