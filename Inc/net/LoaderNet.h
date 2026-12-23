/* LoaderNet.h: the network for loadable programs (Src/net/LoaderNet.c), the loader's services of version 21, and TLS
   of version 27 (Inc/cmm2img.h has what each does). */
#ifndef LOADERNET_H
#define LOADERNET_H
#include <stdint.h>

int LoaderNetPoll(void);    // (net_poll: waits for the start-up's join, if its first try is still going on)
int LoaderNetJoin(const char *ssid, const char *password);
int LoaderNetLeave(void);
int LoaderNetIfconfig(uint8_t a[16]);
int LoaderNetDns(const char *name, uint8_t ip[4]);
int LoaderSockOpen(int type);
int LoaderSockBind(int h, int port);
int LoaderSockConnect(int h, const uint8_t ip[4], int port);
int LoaderSockListen(int h, int backlog);
int LoaderSockAccept(int h, uint8_t ip[4], int *port);
int LoaderSockSend(int h, const uint8_t *buf, int n, const uint8_t *ip, int port);
int LoaderSockRecv(int h, uint8_t *buf, int n, uint8_t *ip, int *port);
int LoaderSockState(int h);
int LoaderSockClose(int h);
int LoaderTlsCa(const char *pem, int len);
int LoaderSockTls(int h, const char *host);
void LoaderNetClose(void);                      // a program's end, or the modules': its handles closed, its CA freed

#endif
