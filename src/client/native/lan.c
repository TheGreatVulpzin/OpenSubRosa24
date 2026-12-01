/* The LAN scan of the native client.
 *
 * The server list pings the broadcast address of each network of this computer, and a server on the
 * network answers. The broadcast address of a network is the address with all host bits set to 1, so it
 * depends on the mask: 192.168.4.255 on a network of 256 addresses, and 26.255.255.255 on a network of
 * 16 million addresses (the network of Radmin VPN). This file reads the adapters of the system, with
 * their masks, and makes the list of those addresses. It also keeps a small log of the scan.
 */
#ifdef SR_CLIENT_NATIVE
#include "native/lan.h"

#include <winsock2.h>
#include <iphlpapi.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LAN_LOG_FILE "lan_scan.log"
#define LAN_BUFFER_START 15000 /* bytes for the first call of the system */
#define LAN_BUFFER_TRIES 3
#define LAN_ALL_BITS 0xffffffffu
#define LAN_LOOPBACK_FIRST_BYTE 127
#define LAN_LINK_LOCAL_PREFIX 0xa9fe /* 169.254 */
#define LAN_NO_HOST_RANGE 0xfffffffeu /* a mask this large or larger has no host addresses to ping */

uint32_t cl_lan_broadcast(uint32_t address, uint32_t mask)
{
    return address | ~mask;
}

/* A network that can hold a server that we ping: not loopback, not link-local, and with a host range. */
static int usable(const LanAdapter *adapter)
{
    if (adapter->address == 0 || (adapter->address >> 24) == LAN_LOOPBACK_FIRST_BYTE)
        return 0;
    if ((adapter->address >> 16) == LAN_LINK_LOCAL_PREFIX)
        return 0;
    return adapter->mask != 0 && adapter->mask < LAN_NO_HOST_RANGE;
}

int cl_lan_targets(const LanAdapter *adapters, int count, LanTarget *out, int max)
{
    int found = 0, i, j;

    for (i = 0; i < count && found < max; i++) {
        uint32_t broadcast;

        if (!usable(&adapters[i]))
            continue;
        broadcast = cl_lan_broadcast(adapters[i].address, adapters[i].mask);
        for (j = 0; j < found; j++)
            if (out[j].broadcast == broadcast)
                break;
        if (j < found)
            continue;
        out[found].local = adapters[i].address;
        out[found].broadcast = broadcast;
        found++;
    }
    return found;
}

int cl_lan_find_adapters(LanAdapter *out, int max)
{
    const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    IP_ADAPTER_ADDRESSES *list = NULL, *adapter;
    ULONG size = LAN_BUFFER_START, result = ERROR_BUFFER_OVERFLOW;
    int count = 0, tries;

    for (tries = 0; tries < LAN_BUFFER_TRIES && result == ERROR_BUFFER_OVERFLOW; tries++) {
        free(list);
        list = (IP_ADAPTER_ADDRESSES *)malloc(size);
        if (list == NULL)
            return 0;
        result = GetAdaptersAddresses(AF_INET, flags, NULL, list, &size);
    }
    if (result != NO_ERROR) {
        free(list);
        return 0;
    }
    for (adapter = list; adapter != NULL && count < max; adapter = adapter->Next) {
        IP_ADAPTER_UNICAST_ADDRESS *unicast;

        if (adapter->OperStatus != IfOperStatusUp || adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
            continue;
        for (unicast = adapter->FirstUnicastAddress; unicast != NULL && count < max; unicast = unicast->Next) {
            const struct sockaddr_in *address = (const struct sockaddr_in *)unicast->Address.lpSockaddr;
            unsigned bits = unicast->OnLinkPrefixLength;

            if (address == NULL || address->sin_family != AF_INET)
                continue;
            out[count].address = ntohl(address->sin_addr.s_addr);
            out[count].mask = bits == 0 ? 0 : bits >= 32 ? LAN_ALL_BITS : LAN_ALL_BITS << (32 - bits);
            count++;
        }
    }
    free(list);
    return count;
}

void cl_lan_log_start(void)
{
    FILE *file = fopen(LAN_LOG_FILE, "w");

    if (file != NULL) {
        fputs("LAN scan log of the server list. Each line is one event.\n", file);
        fclose(file);
    }
}

void cl_lan_log(const char *format, ...)
{
    FILE *file = fopen(LAN_LOG_FILE, "a");
    va_list arguments;

    if (file == NULL)
        return;
    va_start(arguments, format);
    vfprintf(file, format, arguments);
    va_end(arguments);
    fputc('\n', file);
    fclose(file);
}
#endif
