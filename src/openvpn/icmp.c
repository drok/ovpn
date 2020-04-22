/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#elif defined(_MSC_VER)
#include "config-msvc.h"
#endif

#include "syshead.h"

#include "icmp.h"
#include "proto.h"
#include "buffer.h"
#include "mtu.h"

#pragma pack(1)

#define OPENVPN_ICMP_DEST_UNREACH       3       /* Destination Unreachable    */
#define OPENVPN_ICMP_FRAG_NEEDED        4       /* Fragmentation Needed/DF set*/

struct openvpn_icmphdr {
  uint8_t          type;
  uint8_t          code;
  uint16_t         checksum;
  union {
        struct {
                uint16_t  id;
                uint16_t  sequence;
        } echo;
        uint32_t  gateway;
        struct {
                uint16_t  __unused;
                uint16_t  mtu;
        } frag;
  } un;
};

/* How much of the original packet to return in the ICMP message */
#define RETURNED_LEN    sizeof(struct openvpn_iphdr)

/* TTL of icmp unreach message */
#define ICMP_TTL    60

static_assert(RETURNED_LEN >= sizeof(struct openvpn_iphdr),
              "ICMP PTB should at least return the IP headers");

uint16_t checksum(void *b, uint16_t len) 
{
  uint16_t *buf = b;
  uint32_t sum = 0;
  uint16_t result;

  for ( sum = 0; len > 1; len -= 2 ) 
    sum += *buf++; 
  if ( len == 1 ) 
    sum += *(uint8_t*)buf; 
  sum = (sum >> 16) + (sum & 0xFFFF); 
  sum += (sum >> 16); 
  result = ~sum; 
  return result; 
}

/* Build an ICMP "Packet too big" message from an input IP packet.
 * It updates the packet in place.
 */
void icmp_ptb_build(struct buffer *buf, uint16_t mtu)
{
  ASSERT (BLEN(buf) >= RETURNED_LEN);

  struct {
    struct openvpn_iphdr ip;
    struct openvpn_icmphdr icmp;
  } *hdr = (void*)BPTR(buf);

  ASSERT (buf_forward_capacity_total(buf) >= RETURNED_LEN + sizeof (*hdr));
  
  struct {
    struct openvpn_iphdr ip;
  } *orig_hdr = (void*) (BPTR(buf) + sizeof(*hdr));
 
  buf_inc_len (buf, -BLEN(buf));
  ASSERT (BLEN(buf) == 0);
  ASSERT (RETURNED_LEN == 20);
  ASSERT (sizeof (*hdr) == 28);
  memmove(buf_write_alloc(buf, RETURNED_LEN + sizeof(*hdr)) + sizeof(*hdr),
        BPTR(buf), RETURNED_LEN);

  ASSERT (BLEN(buf) == 48);
  hdr->ip.daddr = orig_hdr->ip.saddr;
  hdr->ip.saddr = orig_hdr->ip.daddr;
  hdr->ip.protocol = OPENVPN_IPPROTO_ICMP;
  hdr->ip.ttl = ICMP_TTL;
  hdr->ip.frag_off = 0;
  hdr->ip.tot_len = htons(RETURNED_LEN + sizeof(*hdr));
  hdr->ip.version_len = 0x45;
  hdr->ip.check = 0;
  hdr->ip.check = checksum(&hdr->ip, sizeof(hdr->ip));

  hdr->icmp.type = OPENVPN_ICMP_DEST_UNREACH;
  hdr->icmp.code = OPENVPN_ICMP_FRAG_NEEDED;
  hdr->icmp.un.frag.mtu = htons(mtu);
  hdr->icmp.un.frag.__unused = 0;
  hdr->icmp.checksum = 0;
  hdr->icmp.checksum = checksum(&hdr->icmp, RETURNED_LEN + sizeof (hdr->icmp));

}

#if defined(NOTIFY_ROUTE_CACHE)
void
icmp_mtu_notify_build(struct buffer *buf,
                      const in_addr_t src,
                      const in_addr_t dst,
                      uint16_t mtu)
{
  ASSERT (BPTR(buf) != NULL);

  struct {
    struct openvpn_iphdr ip;
    struct openvpn_icmphdr icmp;
    struct openvpn_iphdr innerip;
  } *hdr = (void*)BPTR(buf);

  ASSERT (BCAP(buf) >= sizeof(*hdr));

  buf_write_alloc(buf, sizeof(*hdr));
          
  hdr->ip.daddr = htonl(dst);
  hdr->ip.saddr = htonl(src);
  hdr->ip.protocol = OPENVPN_IPPROTO_ICMP;
  hdr->ip.ttl = ICMP_TTL;
  hdr->ip.frag_off = 0;
  hdr->ip.tot_len = htons(sizeof(*hdr));
  hdr->ip.version_len = 0x45;
  hdr->ip.check = 0;
  hdr->ip.check = checksum(&hdr->ip, sizeof(hdr->ip));

  hdr->innerip.daddr = htonl(src);
  hdr->innerip.saddr = htonl(dst);
  hdr->innerip.protocol = OPENVPN_IPPROTO_ICMP;
  hdr->innerip.ttl = ICMP_TTL;
  hdr->innerip.frag_off = 0;
  hdr->innerip.tot_len = htons(1500);
  hdr->innerip.version_len = 0x45;
  hdr->innerip.check = 0;
  hdr->innerip.check = checksum(&hdr->innerip, sizeof(hdr->innerip));

  hdr->icmp.type = OPENVPN_ICMP_DEST_UNREACH;
  hdr->icmp.code = OPENVPN_ICMP_FRAG_NEEDED;
  hdr->icmp.un.frag.mtu = htons(mtu);
  hdr->icmp.un.frag.__unused = 0;
  hdr->icmp.checksum = 0;
  hdr->icmp.checksum = checksum(&hdr->icmp, sizeof (hdr->icmp) + sizeof(hdr->innerip));

}
#endif

#define OPENVPN_ICMPV6_PKT_TOOBIG       2       /* IPv6 Packet Too Big */
struct openvpn_icmpv6hdr {
  uint8_t          type;
  uint8_t          code;
  uint16_t         cksum;
  union {
    uint32_t       un_data32[1];
    uint16_t       un_data16[2];
    uint8_t        un_data8[4];

    struct {
            uint16_t          identifier;
            uint16_t          sequence;
    } u_echo;

    uint32_t       u_nd_advt;
    uint32_t       u_nd_ra;
  } un;
};

struct openvpn_ipv6pseudohdr {
  struct  in6_addr        saddr;
  struct  in6_addr        daddr;
  uint32_t                len;
  uint32_t                nexthdr;
};


#define RETURNED_LEN_V6 (IPV6_MIN_MTU - sizeof (struct openvpn_icmpv6hdr) - sizeof (struct openvpn_ipv6hdr))

/* Build an ICMP "Packet too big" message from an input IP packet.
 * It updates the packet in place.
 */
void icmpv6_ptb_build(struct buffer *buf, uint16_t mtu)
{
  struct {
    struct openvpn_ipv6hdr ip;
    struct openvpn_icmpv6hdr icmp;
  } *hdr = (void*)BPTR(buf);

  ASSERT (buf_forward_capacity_total(buf) >= RETURNED_LEN_V6 + sizeof (*hdr));
  
  struct {
    struct openvpn_ipv6hdr ip;
  } *orig_hdr = (void*) (BPTR(buf) + sizeof(*hdr));

  uint16_t returned_len = MIN(RETURNED_LEN_V6, BLEN(buf));

  buf_inc_len (buf, -BLEN(buf));
  memmove(buf_write_alloc(buf, returned_len + sizeof(*hdr)) + sizeof(*hdr),
        BPTR(buf), returned_len);

  hdr->ip.daddr = orig_hdr->ip.saddr;
  hdr->ip.saddr = orig_hdr->ip.daddr;
  hdr->ip.nexthdr = OPENVPN_IPPROTO_ICMPV6;
  hdr->ip.hop_limit = ICMP_TTL;
  hdr->ip.payload_len = htons(returned_len + sizeof(hdr->icmp));
  /* Do not set version, traffic class or flow label, they will be inherited
   * from the bounced packet*/

  struct openvpn_ipv6pseudohdr pseudohdr;
  pseudohdr.daddr = orig_hdr->ip.saddr;
  pseudohdr.saddr = orig_hdr->ip.daddr;
  pseudohdr.len = htonl(returned_len + sizeof(hdr->icmp));
  pseudohdr.nexthdr = htonl(OPENVPN_IPPROTO_ICMPV6);
  uint32_t cksum = (~checksum(&pseudohdr, sizeof(pseudohdr)) & 0xffff);

  hdr->icmp.type = OPENVPN_ICMPV6_PKT_TOOBIG;
  hdr->icmp.code = 0;
  hdr->icmp.un.un_data32[0] = htonl(mtu);
  hdr->icmp.cksum = 0;
  
  cksum += (~checksum(&hdr->icmp, returned_len + sizeof (hdr->icmp)) & 0xffff);
  cksum = (cksum >> 16) + (cksum & 0xffff);
  cksum += (cksum >> 16);

  hdr->icmp.cksum = ~cksum;
}
