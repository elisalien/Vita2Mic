#ifndef V2M_HTTPD_H
#define V2M_HTTPD_H

#include "config.h"

int  httpd_start(V2M_Config *shared_cfg, int port);
void httpd_stop(void);
void httpd_lock(void);
void httpd_unlock(void);
int  httpd_take_dirty(void);

#endif /* V2M_HTTPD_H */
