#ifndef V2M_NET_H
#define V2M_NET_H

int  v2m_net_bootstrap(void);
int  v2m_net_local_ip(char *out, unsigned int out_size);
void v2m_net_shutdown(void);

#endif /* V2M_NET_H */
