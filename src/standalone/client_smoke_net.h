/* Network helpers of the smoke driver (client_smoke_net.c). */
#ifndef CLIENT_SMOKE_NET_H
#define CLIENT_SMOKE_NET_H

int smoke_local_port(unsigned handle);
int smoke_send_pongs(int target_port, int count, int version);

#endif
