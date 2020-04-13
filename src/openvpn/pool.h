/*
 *  OpenVPN -- An application to securely tunnel IP networks
 *             over a single TCP/UDP port, with support for SSL/TLS-based
 *             session authentication and key exchange,
 *             packet encryption, packet authentication, and
 *             packet compression.
 *
 *  Copyright (C) 2002-2017 OpenVPN Technologies, Inc. <sales@openvpn.net>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 2
 *  as published by the Free Software Foundation.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program (see the file COPYING included with this
 *  distribution); if not, write to the Free Software Foundation, Inc.,
 *  59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef POOL_H
#define POOL_H

#if P2MP

/*#define IFCONFIG_POOL_TEST*/

#include "basic.h"
#include "status.h"
#include "mroute.h"
#include <sys/queue.h>

#define IFCONFIG_POOL_MAX         65536
#define IFCONFIG_POOL_MIN_NETBITS    16

#define IFCONFIG_POOL_30NET   0
#define IFCONFIG_POOL_INDIV   1

struct route_entry {
    LIST_ENTRY(route_entry) entries;
    struct multi_route *route;
};
LIST_HEAD(netlink_routes, route_entry);

struct ifconfig_pool_entry
{
  bool in_use;
  char *common_name;
  time_t last_release;
  bool fixed;
  /* Routes allocated in the kernel to this endpoint/gateway, learnt via netlink
   */
  struct netlink_routes routes;
};

struct ifconfig_pool
{
  in_addr_t base;
  int size;
  int type;
  bool duplicate_cn;
  bool ipv6;
  struct in6_addr base_ipv6;
  unsigned int size_ipv6;
  struct ifconfig_pool_entry *list;
};

struct ifconfig_pool_persist
{
  struct status_output *file;
  bool fixed;
};

typedef int ifconfig_pool_handle;

struct ifconfig_pool *ifconfig_pool_init (int type, in_addr_t start, in_addr_t end, const bool duplicate_cn, const bool ipv6_pool, const struct in6_addr ipv6_base, const int ipv6_netbits );

void ifconfig_pool_free (struct ifconfig_pool *pool);

bool ifconfig_pool_verify_range (const int msglevel, const in_addr_t start, const in_addr_t end);

ifconfig_pool_handle ifconfig_pool_acquire (struct ifconfig_pool *pool, in_addr_t *local, in_addr_t *remote, struct in6_addr *remote_ipv6, const char *common_name);

bool ifconfig_pool_release (struct ifconfig_pool* pool, ifconfig_pool_handle hand, const bool hard);

struct ifconfig_pool_persist *ifconfig_pool_persist_init (const char *filename, int refresh_freq);
void ifconfig_pool_persist_close (struct ifconfig_pool_persist *persist);
bool ifconfig_pool_write_trigger (struct ifconfig_pool_persist *persist);

void ifconfig_pool_read (struct ifconfig_pool_persist *persist, struct ifconfig_pool *pool);
void ifconfig_pool_write (struct ifconfig_pool_persist *persist, const struct ifconfig_pool *pool);

void ifconfig_pool_add_route (struct ifconfig_pool* pool, struct mroute_addr *gateway, struct multi_route *route);
void ifconfig_pool_del_route (struct ifconfig_pool* pool, struct mroute_addr *gateway, struct multi_route *route);
void ifconfig_pool_del_routes (struct ifconfig_pool* pool, struct multi_route *route);

#define IN6_ARE_ADDR_WITHIN(a,b,r) \
        ((((__const uint32_t *) (a))[0] == ((__const uint32_t *) (b))[0])     \
         && (((__const uint32_t *) (a))[1] == ((__const uint32_t *) (b))[1])  \
         && (((__const uint32_t *) (a))[2] == ((__const uint32_t *) (b))[2])  \
         && (ntohl(((__const uint32_t *) (a))[3]) >= ntohl(((__const uint32_t *) (b))[3])) \
         && (ntohl(((__const uint32_t *) (a))[3]) < r + ntohl(((__const uint32_t *) (b))[3])) )

#if IFCONFIG_POOL_MAX > UINT32_MAX
/* The IPv6 ranged comparison macro assumes the range is a uint32 or smaller.
 * If pool sizes larger than UINT32_MAX are ever implemented, the IN6_ARE_ADDR_WITHIN
 * macro needs to be re-worked
 */
#error IN6_ARE_ADDR_WITHIN(a,b,r) is not compatible for IFCONFIG_POOL_MAX > UINT32_MAX
#endif

bool static inline
ifconfig_pool_contains (struct ifconfig_pool *pool, const struct mroute_addr *addrp, bool ipv6)
{
  bool ret = false;
  if (pool)
    {
      if (ipv6)
        {
          ret = pool->ipv6 && IN6_ARE_ADDR_WITHIN(&addrp->v6.addr, &pool->base_ipv6, pool->size_ipv6);
        }
      else
        {
          in_addr_t addr = ntohl(addrp->v4.addr);
          switch (pool->type)
            {
            case IFCONFIG_POOL_30NET:
              ret = (addr >= pool->base - 4 &&
                     addr <= pool->base + ((pool->size << 2) | 3)) ;
              break;
            case IFCONFIG_POOL_INDIV:
              /*
               * answer positive for the server's address, and for the bcast
               * addr at the end of the range
               */
              ret = (addr >= pool->base - 2 && addr <= pool->base + pool->size);

              break;
            default:
              ASSERT (0);
            }
        }
    }
  return ret;
}
#ifdef IFCONFIG_POOL_TEST
void ifconfig_pool_test (in_addr_t start, in_addr_t end);
#endif

in_addr_t
ifconfig_pool_handle_to_ip_base (const struct ifconfig_pool* pool, ifconfig_pool_handle hand);

struct in6_addr
ifconfig_pool_handle_to_ipv6_base (const struct ifconfig_pool* pool, ifconfig_pool_handle hand);

#endif
#endif
