#ifndef V2M_CONFIG_JSON_H
#define V2M_CONFIG_JSON_H

#include "config.h"

int config_to_json(const V2M_Config *cfg, char *out, int out_size);
int config_from_json(V2M_Config *cfg, char *text);

#endif /* V2M_CONFIG_JSON_H */
