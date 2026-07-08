#include <string.h>
#include <stdio.h>

#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/rtc.h>
#include <psp2/io/stat.h>

#include <vita2d.h>

#include "audio.h"
#include "config.h"
#include "httpd.h"
#include "net.h"
#include "transport.h"
#include "ui.h"
#include "../../protocol/v2m_protocol.h"

static uint64_t now_us(void)
{
    SceRtcTick tick;
    sceRtcGetCurrentTick(&tick);
    return tick.tick;
}

static void apply_config_to_runtime(V2M_Config *cfg, V2M_Audio *audio,
                                    V2M_Transport *transport,
                                    V2M_TransportConfig *tcfg,
                                    int *transport_ok)
{
    audio->gain = cfg->gain;
    audio->muted = cfg->muted;

    tcfg->pc_ip   = cfg->pc_ip;
    tcfg->pc_port = (uint16_t)cfg->pc_port;

    if (*transport_ok) {
        transport->shutdown(transport);
        *transport_ok = 0;
    }
    if (v2m_transport_create(transport, tcfg) == 0 &&
        transport->init(transport, tcfg) == 0) {
        *transport_ok = 1;
    }
}

int main(void)
{
    V2M_Config cfg;
    v2m_config_load(&cfg);
    sceIoMkdir("ux0:data/vita2mic", 0777);

    /* Ouvrir le micro AVANT vita2d (ordre recommande par le sample vitasdk). */
    V2M_Audio audio;
    int audio_ok = 0;
    int open_ret = v2m_audio_open(&audio, cfg.grain, cfg.sample_rate);
    if (open_ret == 0) {
        audio_ok = 1;
        audio.gain = cfg.gain;
        audio.muted = cfg.muted;
    } else {
        audio.open_error = open_ret;
    }

    vita2d_init();
    vita2d_set_clear_color(RGBA8(0x10, 0x10, 0x14, 0xFF));
    vita2d_pgf *font = vita2d_load_default_pgf();

    int net_ok = (v2m_net_bootstrap() == 0);
    char local_ip[16] = "0.0.0.0";
    if (net_ok)
        v2m_net_local_ip(local_ip, sizeof(local_ip));

    int http_ok = net_ok && (httpd_start(&cfg, cfg.http_port) == 0);

    V2M_Transport transport;
    V2M_TransportConfig tcfg;
    tcfg.kind    = V2M_TRANSPORT_WIFI;
    tcfg.pc_ip   = cfg.pc_ip;
    tcfg.pc_port = (uint16_t)cfg.pc_port;
    int transport_ok = net_ok &&
                       (v2m_transport_create(&transport, &tcfg) == 0) &&
                       (transport.init(&transport, &tcfg) == 0);

    int streaming = 0;
    uint32_t seq = 0;
    uint32_t sent_ok = 0;
    uint32_t sent_err = 0;

    SceCtrlData pad, old_pad;
    memset(&old_pad, 0, sizeof(old_pad));
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);

    int running = 1;
    while (running) {
        if (http_ok && httpd_take_dirty()) {
            httpd_lock();
            apply_config_to_runtime(&cfg, &audio, &transport, &tcfg, &transport_ok);
            httpd_unlock();
            v2m_config_save(&cfg);
        }

        sceCtrlPeekBufferPositive(0, &pad, 1);
        unsigned int pressed = pad.buttons & ~old_pad.buttons;

        if (pressed & SCE_CTRL_START)
            running = 0;
        if (pressed & SCE_CTRL_CROSS) {
            if (streaming && transport_ok) {
                transport.send_bye(&transport);
                seq = 0;
            }
            streaming = !streaming;
        }
        if (pressed & SCE_CTRL_SQUARE) {
            cfg.muted = !cfg.muted;
            audio.muted = cfg.muted;
        }
        if (pressed & SCE_CTRL_LEFT) {
            cfg.gain = cfg.gain > 0.25f ? cfg.gain - 0.25f : 0.0f;
            audio.gain = cfg.gain;
        }
        if (pressed & SCE_CTRL_RIGHT) {
            cfg.gain = cfg.gain < 4.0f ? cfg.gain + 0.25f : 4.0f;
            audio.gain = cfg.gain;
        }

        old_pad = pad;

        if (streaming && transport_ok) {
            if (seq == 0)
                transport.send_hello(&transport, (uint16_t)cfg.sample_rate,
                                     1, 16, V2M_CODEC_PCM_S16LE);
        }

        if (audio_ok) {
            v2m_audio_read(&audio);
            if ((audio.reads_ok & 31u) == 0)
                v2m_audio_poll_hw_status(&audio);
        }

        if (streaming && transport_ok && audio_ok) {
            int r = transport.send_audio(&transport, audio.buffer,
                                         (uint16_t)audio.buffer_samples,
                                         seq++, now_us(), cfg.muted);
            if (r == 0) sent_ok++; else sent_err++;
        }

        V2M_UiState ui = {
            .streaming = streaming,
            .http_ok = http_ok,
            .local_ip = local_ip,
            .cfg = &cfg,
            .audio = &audio,
            .audio_ok = audio_ok,
            .transport_ok = transport_ok,
            .seq = seq,
            .sent_ok = sent_ok,
            .sent_err = sent_err
        };

        vita2d_start_drawing();
        vita2d_clear_screen();
        v2m_ui_draw(font, &ui);
        vita2d_end_drawing();
        vita2d_swap_buffers();
    }

    if (transport_ok) {
        transport.send_bye(&transport);
        transport.shutdown(&transport);
    }
    if (http_ok)
        httpd_stop();
    if (audio_ok)
        v2m_audio_close(&audio);
    v2m_config_save(&cfg);
    vita2d_free_pgf(font);
    vita2d_fini();
    v2m_net_shutdown();

    sceKernelExitProcess(0);
    return 0;
}
