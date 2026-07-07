#include "httpd.h"
#include "config_json.h"
#include "net.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <psp2/net/net.h>
#include <psp2/kernel/threadmgr.h>

#define REQ_BUF   8192
#define RESP_BUF  8192

static V2M_Config *s_cfg = NULL;
static int         s_port = 8080;
static int         s_listen = -1;
static int         s_running = 0;
static SceUID      s_thread = -1;
static SceUID      s_mutex = -1;
static volatile int s_dirty = 0;

static const char *CORS =
    "Access-Control-Allow-Origin: *\r\n"
    "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
    "Access-Control-Allow-Headers: Content-Type\r\n";

void httpd_lock(void)   { if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL); }
void httpd_unlock(void) { if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1); }

int httpd_take_dirty(void)
{
    int d = s_dirty;
    s_dirty = 0;
    return d;
}

static void send_all(int cs, const char *buf, int len)
{
    int off = 0;
    while (off < len) {
        int r = sceNetSend(cs, buf + off, len - off, 0);
        if (r <= 0) break;
        off += r;
    }
}

static void send_response(int cs, const char *status, const char *ctype,
                          const char *body, int body_len)
{
    static char hdr[512];
    int hl = snprintf(hdr, sizeof(hdr),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "%s"
        "\r\n",
        status, ctype, body_len, CORS);
    send_all(cs, hdr, hl);
    if (body && body_len > 0)
        send_all(cs, body, body_len);
}

static void handle_request(int cs, char *req, char *body, int body_len)
{
    static char resp[RESP_BUF];

    char method[8] = {0}, path[64] = {0};
    sscanf(req, "%7s %63s", method, path);

    if (strcmp(method, "OPTIONS") == 0) {
        send_response(cs, "204 No Content", "text/plain", "", 0);
        return;
    }

    if (strcmp(path, "/config") == 0 && strcmp(method, "GET") == 0) {
        httpd_lock();
        int len = config_to_json(s_cfg, resp, sizeof(resp));
        httpd_unlock();
        if (len < 0) {
            send_response(cs, "500 Internal Server Error", "text/plain", "err", 3);
            return;
        }
        send_response(cs, "200 OK", "application/json", resp, len);
        return;
    }

    if (strcmp(path, "/config") == 0 && strcmp(method, "POST") == 0) {
        if (!body || body_len <= 0) {
            send_response(cs, "400 Bad Request", "text/plain", "no body", 7);
            return;
        }
        V2M_Config tmp;
        if (config_from_json(&tmp, body) != 0) {
            send_response(cs, "400 Bad Request", "application/json",
                          "{\"ok\":false}", 12);
            return;
        }
        httpd_lock();
        *s_cfg = tmp;
        s_dirty = 1;
        httpd_unlock();
        send_response(cs, "200 OK", "application/json", "{\"ok\":true}", 11);
        return;
    }

    if (strcmp(path, "/status") == 0 && strcmp(method, "GET") == 0) {
        char ip[16] = "0.0.0.0";
        v2m_net_local_ip(ip, sizeof(ip));
        httpd_lock();
        char tip[16];
        strncpy(tip, s_cfg->pc_ip, sizeof(tip));
        unsigned int port = s_cfg->pc_port;
        httpd_unlock();
        int len = snprintf(resp, sizeof(resp),
            "{\"app\":\"Vita2MIC\",\"version\":\"1.0\",\"ip\":\"%s\","
            "\"target\":{\"ip\":\"%s\",\"port\":%u}}",
            ip, tip, port);
        send_response(cs, "200 OK", "application/json", resp, len);
        return;
    }

    send_response(cs, "404 Not Found", "text/plain", "not found", 9);
}

static void serve_client(int cs)
{
    static char req[REQ_BUF];
    int total = 0;
    int header_end = -1;

    while (total < REQ_BUF - 1) {
        int r = sceNetRecv(cs, req + total, REQ_BUF - 1 - total, 0);
        if (r <= 0) break;
        total += r;
        req[total] = '\0';
        char *he = strstr(req, "\r\n\r\n");
        if (he) { header_end = (int)(he - req) + 4; break; }
    }
    if (header_end < 0) return;

    int content_len = 0;
    char *cl = strstr(req, "Content-Length:");
    if (!cl) cl = strstr(req, "content-length:");
    if (cl) content_len = atoi(cl + 15);

    int body_have = total - header_end;
    while (body_have < content_len && total < REQ_BUF - 1) {
        int r = sceNetRecv(cs, req + total, REQ_BUF - 1 - total, 0);
        if (r <= 0) break;
        total += r;
        body_have = total - header_end;
    }
    req[total] = '\0';

    char *body = content_len > 0 ? (req + header_end) : NULL;
    handle_request(cs, req, body, content_len);
}

static int server_thread(SceSize args, void *argp)
{
    (void)args; (void)argp;

    s_listen = sceNetSocket("v2m_httpd", SCE_NET_AF_INET, SCE_NET_SOCK_STREAM, 0);
    if (s_listen < 0) return -1;

    int on = 1;
    sceNetSetsockopt(s_listen, SCE_NET_SOL_SOCKET, SCE_NET_SO_REUSEADDR, &on, sizeof(on));

    SceNetSockaddrIn addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = SCE_NET_AF_INET;
    addr.sin_port   = sceNetHtons((uint16_t)s_port);
    addr.sin_addr.s_addr = 0;

    if (sceNetBind(s_listen, (SceNetSockaddr *)&addr, sizeof(addr)) < 0) {
        sceNetSocketClose(s_listen);
        s_listen = -1;
        return -1;
    }
    if (sceNetListen(s_listen, 2) < 0) {
        sceNetSocketClose(s_listen);
        s_listen = -1;
        return -1;
    }

    while (s_running) {
        SceNetSockaddrIn caddr;
        unsigned int clen = sizeof(caddr);
        int cs = sceNetAccept(s_listen, (SceNetSockaddr *)&caddr, &clen);
        if (cs < 0) break;
        serve_client(cs);
        sceNetSocketClose(cs);
    }

    if (s_listen >= 0) {
        sceNetSocketClose(s_listen);
        s_listen = -1;
    }
    return 0;
}

int httpd_start(V2M_Config *shared_cfg, int port)
{
    if (!shared_cfg) return -1;
    s_cfg = shared_cfg;
    s_port = port > 0 ? port : 8080;

    s_mutex = sceKernelCreateMutex("v2m_cfg", 0, 0, NULL);
    if (s_mutex < 0) return -1;

    s_running = 1;
    s_thread = sceKernelCreateThread("v2m_httpd", server_thread,
                                     0x10000100, 0x10000, 0, 0, NULL);
    if (s_thread < 0) {
        s_running = 0;
        return -1;
    }
    sceKernelStartThread(s_thread, 0, NULL);
    return 0;
}

void httpd_stop(void)
{
    s_running = 0;
    if (s_listen >= 0) {
        sceNetSocketClose(s_listen);
        s_listen = -1;
    }
    if (s_thread >= 0) {
        sceKernelWaitThreadEnd(s_thread, NULL, NULL);
        sceKernelDeleteThread(s_thread);
        s_thread = -1;
    }
    if (s_mutex >= 0) {
        sceKernelDeleteMutex(s_mutex);
        s_mutex = -1;
    }
}
