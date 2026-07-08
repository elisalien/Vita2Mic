#include "ui.h"

#include <stdio.h>

#define SCREEN_W 960
#define SCREEN_H 544

static void draw_toggle(vita2d_pgf *font, int x, int y, const char *label,
                        int on, int width)
{
    int h = 28;
    unsigned int bg = on ? RGBA8(40, 120, 70, 255) : RGBA8(55, 55, 65, 255);
    unsigned int border = on ? RGBA8(120, 255, 160, 255) : RGBA8(120, 120, 130, 255);
    unsigned int text = on ? RGBA8(220, 255, 220, 255) : RGBA8(180, 180, 190, 255);

    vita2d_draw_rectangle(x, y, width, h, bg);
    vita2d_draw_rectangle(x, y, width, 2, border);
    vita2d_draw_rectangle(x, y + h - 2, width, 2, border);
    vita2d_draw_rectangle(x, y, 2, h, border);
    vita2d_draw_rectangle(x + width - 2, y, 2, h, border);

    char state[64];
    snprintf(state, sizeof(state), "%s  [%s]", label, on ? "ON" : "OFF");
    vita2d_pgf_draw_text(font, x + 10, y + 20, text, 0.95f, state);
}

static void draw_panel_header(vita2d_pgf *font, int x, int y, const char *title)
{
    vita2d_pgf_draw_text(font, x, y, RGBA8(255, 255, 255, 255), 1.0f, title);
}

void v2m_ui_draw(vita2d_pgf *font, const V2M_UiState *st)
{
    if (!font || !st || !st->cfg)
        return;

    char line[160];
    int x = 20;
    int y = 20;
    const int panel_w = SCREEN_W - 40;

    draw_panel_header(font, x, y, "Vita2MIC — Micro vers PC");
    y += 30;

    /* --- Etats ON/OFF --- */
    draw_toggle(font, x, y, "Envoi reseau (CROIX)", st->streaming, panel_w);
    y += 36;
    draw_toggle(font, x, y, "Mute micro (CARRE)", st->cfg->muted, panel_w);
    y += 36;
    draw_toggle(font, x, y, "Config HTTP", st->http_ok, panel_w);
    y += 44;

    /* --- Gain --- */
    snprintf(line, sizeof(line), "Gain (L/R) : %.2fx", st->cfg->gain);
    vita2d_pgf_draw_text(font, x, y, RGBA8(200, 220, 255, 255), 0.95f, line);
    y += 22;
    int gain_w = panel_w;
    vita2d_draw_rectangle(x, y, gain_w, 12, RGBA8(40, 40, 50, 255));
    int gain_fill = (int)((st->cfg->gain / 4.0f) * (float)gain_w);
    if (gain_fill > gain_w) gain_fill = gain_w;
    if (gain_fill > 0)
        vita2d_draw_rectangle(x, y, gain_fill, 12, RGBA8(100, 160, 255, 255));
    y += 28;

    /* --- VU meter --- */
    float level = st->audio ? st->audio->peak_level : 0.0f;
    vita2d_pgf_draw_text(font, x, y, RGBA8(200, 220, 255, 255), 0.95f,
                         "Niveau micro (parlez pres du Vita) :");
    y += 22;
    int bar_w = panel_w;
    int bar_h = 24;
    vita2d_draw_rectangle(x, y, bar_w, bar_h, RGBA8(40, 40, 50, 255));
    int fill = (int)(level * (float)bar_w);
    if (fill > bar_w) fill = bar_w;
    unsigned int vu_col = level > 0.05f ? RGBA8(80, 220, 120, 255)
                                        : RGBA8(90, 90, 100, 255);
    if (fill > 0)
        vita2d_draw_rectangle(x, y, fill, bar_h, vu_col);
    snprintf(line, sizeof(line), "%.0f%%", level * 100.0f);
    vita2d_pgf_draw_text(font, x + bar_w - 60, y + 18, RGBA8(255, 255, 255, 255),
                         0.9f, line);
    y += 36;

    /* --- Reseau --- */
    snprintf(line, sizeof(line), "Vita IP : %s", st->local_ip ? st->local_ip : "?");
    vita2d_pgf_draw_text(font, x, y, RGBA8(180, 200, 230, 255), 0.9f, line);
    y += 20;
    snprintf(line, sizeof(line), "Cible PC : %s:%u  |  HTTP : :%d",
             st->cfg->pc_ip, st->cfg->pc_port, st->cfg->http_port);
    vita2d_pgf_draw_text(font, x, y, RGBA8(180, 200, 230, 255), 0.9f, line);
    y += 24;

    if (st->audio_ok && st->audio) {
        snprintf(line, sizeof(line),
                 "Micro : %s grain=%d  |  OK=%u busy=%u err=%u",
                 v2m_audio_port_label(st->audio->port_type),
                 st->audio->grain, st->audio->reads_ok,
                 st->audio->read_busy, st->audio->read_errors);
        vita2d_pgf_draw_text(font, x, y, RGBA8(160, 180, 210, 255), 0.85f, line);
        y += 20;
    }

    if (st->streaming) {
        snprintf(line, sizeof(line), "Stream seq=%u  paquets OK=%u ERR=%u",
                 st->seq, st->sent_ok, st->sent_err);
        vita2d_pgf_draw_text(font, x, y, RGBA8(120, 255, 140, 255), 0.9f, line);
        y += 22;
    }

    /* --- Erreurs --- */
    if (!st->audio_ok) {
        snprintf(line, sizeof(line), "ERREUR micro (code 0x%08X)",
                 st->audio ? st->audio->open_error : 0);
        vita2d_pgf_draw_text(font, x, y, RGBA8(255, 90, 90, 255), 0.95f, line);
        y += 22;
    } else if (st->audio && st->audio->hw_disabled) {
        vita2d_pgf_draw_text(font, x, y, RGBA8(255, 90, 90, 255), 0.95f,
                             "Micro coupe : menu rapide PS > decocher Desactiver le micro");
        y += 22;
    } else if (st->audio && st->audio->read_errors > 0) {
        snprintf(line, sizeof(line), "Lectures micro en echec (dernier 0x%08X)",
                 st->audio->last_read_error);
        vita2d_pgf_draw_text(font, x, y, RGBA8(255, 160, 90, 255), 0.95f, line);
        y += 22;
    } else if (!st->transport_ok) {
        vita2d_pgf_draw_text(font, x, y, RGBA8(255, 90, 90, 255), 0.95f,
                             "ERREUR reseau / transport UDP");
        y += 22;
    } else if (st->audio && st->audio->reads_ok > 30 && level < 0.01f) {
        vita2d_pgf_draw_text(font, x, y, RGBA8(255, 200, 100, 255), 0.9f,
                             "Micro silencieux — parlez ou testez plus fort");
        y += 22;
    }

    vita2d_pgf_draw_text(font, x, SCREEN_H - 52, RGBA8(150, 150, 160, 255),
                         0.85f, "CROIX = envoi   CARRE = mute   L/R = gain");
    vita2d_pgf_draw_text(font, SCREEN_W - 170, SCREEN_H - 52,
                         RGBA8(170, 170, 180, 255), 0.8f, "by Elisalien");
    vita2d_pgf_draw_text(font, x, SCREEN_H - 30, RGBA8(150, 150, 160, 255),
                         0.85f, "START = quitter");
}
