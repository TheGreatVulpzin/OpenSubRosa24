/* The LAN scan of the native client: the broadcast address of each network adapter. See lan.c. */
#ifndef CL_NATIVE_LAN_H
#define CL_NATIVE_LAN_H

#ifdef SR_CLIENT_NATIVE
#include <stdint.h>

/* An IPv4 address of this computer and its network mask, both in host order. */
typedef struct LanAdapter {
    uint32_t address;
    uint32_t mask;
} LanAdapter;

/* A broadcast address to ping, and the address of this computer on that network. Host order. */
typedef struct LanTarget {
    uint32_t local;
    uint32_t broadcast;
} LanTarget;

/* The broadcast address of a network: the address with all host bits set to 1. */
uint32_t cl_lan_broadcast(uint32_t address, uint32_t mask);

/* Make the list of broadcast addresses from a list of adapters. An address of the loopback range
 * (127.x.x.x), a link-local address (169.254.x.x), a mask with no host range (/31 and /32) and a mask of 0
 * give no target. Two adapters on one network give one target. The result is the number of targets. */
int cl_lan_targets(const LanAdapter *adapters, int count, LanTarget *out, int max);

/* Read the IPv4 addresses and masks of the adapters that are up. The result is the number of entries,
 * or 0 when the system gives no list. */
int cl_lan_find_adapters(LanAdapter *out, int max);

/* The text file lan_scan.log in the game folder. cl_lan_log_start empties it. Each line is one scan event. */
void cl_lan_log_start(void);
void cl_lan_log(const char *format, ...);
#endif

#endif
