#ifndef V2M_STORAGE_H
#define V2M_STORAGE_H

#include "config.h"

#define STORAGE_DIR  "ux0:data/vita2mic"
#define STORAGE_PATH "ux0:data/vita2mic/config.json"

int storage_save_config(const V2M_Config *cfg);
int storage_load_config(V2M_Config *cfg);

#endif /* V2M_STORAGE_H */
