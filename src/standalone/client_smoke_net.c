/* Network helpers of the smoke driver. They use winsock only, so they stay apart from the client headers,
 * which declare the same functions with other prototypes. */
#include <winsock2.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "client_smoke_net.h"

enum {
    PONG_SIZE = 49,   /* magic, kind, version, nonce, 20 bits of state, name, account key */
    PONG_BATCH = 100, /* pongs sent before a short pause, so the receive buffer does not overflow */
    PONG_PAUSE_MS = 30
};

/* The port that the system gave to a socket. The result is 0 when the socket has no port yet. */
int smoke_local_port(unsigned handle)
{
    struct sockaddr_in address;
    int length = (int)sizeof address;

    memset(&address, 0, sizeof address);
    if (getsockname((SOCKET)handle, (struct sockaddr *)&address, &length) != 0)
        return 0;
    return (int)ntohs(address.sin_port);
}

/* Send count valid pongs to 127.0.0.1:target_port. Each pong comes from its own socket, so each one has
 * another sender port. The result is the number of pongs sent. */
int smoke_send_pongs(int target_port, int count, int version)
{
    static const unsigned char magic[4] = {'7', 'D', 'F', 'P'};
    WSADATA data;
    SOCKET *sockets;
    struct sockaddr_in target;
    int sent = 0, i;

    if (count <= 0 || WSAStartup(MAKEWORD(2, 2), &data) != 0)
        return 0;
    sockets = (SOCKET *)calloc((size_t)count, sizeof *sockets);
    if (sockets == NULL) {
        WSACleanup();
        return 0;
    }
    memset(&target, 0, sizeof target);
    target.sin_family = AF_INET;
    target.sin_port = htons((unsigned short)target_port);
    target.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (i = 0; i < count; i++) {
        unsigned char pong[PONG_SIZE];
        struct sockaddr_in local;

        sockets[i] = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sockets[i] == INVALID_SOCKET)
            continue;
        memset(&local, 0, sizeof local);
        local.sin_family = AF_INET;
        local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (bind(sockets[i], (struct sockaddr *)&local, (int)sizeof local) != 0)
            continue;
        memset(pong, 0, sizeof pong);
        memcpy(pong, magic, sizeof magic);
        pong[4] = 1;                 /* kind: pong */
        pong[5] = (unsigned char)version;
        pong[10] = 0x13;             /* game type 3 in 4 bits, players 1 in 8 bits */
        pong[11] = 0x80;             /* max players 8 */
        snprintf((char *)pong + 13, 32, "Flood %d", i);
        if (sendto(sockets[i], (const char *)pong, PONG_SIZE, 0, (struct sockaddr *)&target, (int)sizeof target) == PONG_SIZE)
            sent++;
        if ((i + 1) % PONG_BATCH == 0)
            Sleep(PONG_PAUSE_MS);
    }
    for (i = 0; i < count; i++)
        if (sockets[i] != INVALID_SOCKET && sockets[i] != 0)
            closesocket(sockets[i]);
    free(sockets);
    WSACleanup();
    return sent;
}
