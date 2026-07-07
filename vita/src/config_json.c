#include "config_json.h"
#include "json.h"

#include <stdio.h>
#include <string.h>

#define JSON_POOL 64

int config_to_json(const V2M_Config *cfg, char *out, int out_size)
{
    int n = 0;
#define APP(...) do { \
        int r = snprintf(out + n, out_size - n, __VA_ARGS__); \
        if (r < 0 || r >= out_size - n) return -1; \
        n += r; \
    } while (0)

    APP("{\n");
    APP("  \"version\": 1,\n");
    APP("  \"target\": { \"ip\": \"%s\", \"port\": %u },\n",
        cfg->pc_ip, cfg->pc_port);
    APP("  \"audio\": { \"grain\": %d, \"sampleRate\": %d, \"gain\": %.3f, \"muted\": %s },\n",
        cfg->grain, cfg->sample_rate, cfg->gain, cfg->muted ? "true" : "false");
    APP("  \"jitterMs\": %d,\n", cfg->jitter_ms);
    APP("  \"httpPort\": %d\n", cfg->http_port);
    APP("}\n");
#undef APP
    return n;
}

int config_from_json(V2M_Config *cfg, char *text)
{
    static JsonNode pool[JSON_POOL];
    JsonNode *root = json_parse(text, pool, JSON_POOL);
    if (!root || root->type != JSON_OBJ)
        return -1;

    V2M_Config in;
    v2m_config_defaults(&in);

    JsonNode *tgt = json_obj_get(root, "target");
    if (tgt) {
        const char *ip = json_str(tgt, "ip", in.pc_ip);
        strncpy(in.pc_ip, ip, sizeof(in.pc_ip) - 1);
        in.pc_port = (unsigned)json_num(tgt, "port", in.pc_port);
    }

    JsonNode *audio = json_obj_get(root, "audio");
    if (audio) {
        in.grain = (int)json_num(audio, "grain", in.grain);
        in.sample_rate = (int)json_num(audio, "sampleRate", in.sample_rate);
        in.gain = (float)json_num(audio, "gain", in.gain);
        in.muted = json_bool(audio, "muted", in.muted);
    }

    in.jitter_ms = (int)json_num(root, "jitterMs", in.jitter_ms);
    in.http_port = (int)json_num(root, "httpPort", in.http_port);

    if (in.grain < 64) in.grain = 64;
    if (in.grain > 2048) in.grain = 2048;
    if (in.sample_rate < 8000) in.sample_rate = 8000;
    if (in.gain < 0.0f) in.gain = 0.0f;
    if (in.gain > 4.0f) in.gain = 4.0f;

    *cfg = in;
    return 0;
}
