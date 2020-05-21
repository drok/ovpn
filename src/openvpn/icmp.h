/*
 *  OpenVPN -- An application to securely tunnel IP networks
 *             over a single UDP port, with support for SSL/TLS-based
 *             session authentication and key exchange,
 *             packet encryption, packet authentication, and
 *             packet compression.
 *
 *  Copyright (C) 2020 Radu Hociung <radu.ovpndev@ohmi.org>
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

#ifndef ICMP_H
#define ICMP_H

#include "proto.h" /* for in_addr_t */
#include "buffer.h" /* for struct buffer */
#include "stdint.h" /* for uint*_t */

#ifdef __cplusplus
extern "C" {
#endif

void icmp_ptb_build(struct buffer *buf, uint16_t mtu, in_addr_t icmpsrc);
void icmpv6_ptb_build(struct buffer *buf, uint16_t mtu, struct in6_addr icmpsrc);

void icmp_unreach_build(struct buffer *buf, in_addr_t icmpsrc);

#if defined(NOTIFY_ROUTE_CACHE)
void icmp_mtu_notify_build(struct buffer *buf,
                           const in_addr_t src,
                           const in_addr_t dst,
                           uint16_t mtu);
void icmpv6_mtu_notify_build(struct buffer *buf,
                             const struct in6_addr src,
                             const struct in6_addr dst,
                             uint16_t mtu);
#endif

#ifdef __cplusplus
}
#endif

#endif /* ICMP_H */

