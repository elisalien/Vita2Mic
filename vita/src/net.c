#include "net.h"

#include <string.h>
#include <stdlib.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>

#define V2M_NET_POOL_SIZE (1 * 1024 * 1024)

static void *g_net_pool = NULL;
static int   g_inited   = 0;

int v2m_net_bootstrap(void)
{
    if (g_inited)
        return 0;

    if (sceSysmoduleLoadModule(SCE_SYSMODULE_NET) < 0)
        return -1;

    g_net_pool = malloc(V2M_NET_POOL_SIZE);
    if (!g_net_pool)
        return -2;

    SceNetInitParam param;
    param.memory = g_net_pool;
    param.size   = V2M_NET_POOL_SIZE;
    param.flags  = 0;

    int ret = sceNetInit(&param);
    if (ret < 0 && ret != (int)0x804101C2) {
        free(g_net_pool);
        g_net_pool = NULL;
        return -3;
    }

    sceNetCtlInit();
    g_inited = 1;
    return 0;
}

int v2m_net_local_ip(char *out, unsigned int out_size)
{
    if (!out || out_size < 16)
        return -1;

    SceNetCtlInfo info;
    memset(&info, 0, sizeof(info));
    if (sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_IP_ADDRESS, &info) < 0) {
        strncpy(out, "0.0.0.0", out_size);
        return -2;
    }
    strncpy(out, info.ip_address, out_size);
    out[out_size - 1] = '\0';
    return 0;
}

void v2m_net_shutdown(void)
{
    if (!g_inited)
        return;
    sceNetCtlTerm();
    sceNetTerm();
    free(g_net_pool);
    g_net_pool = NULL;
    g_inited = 0;
}
