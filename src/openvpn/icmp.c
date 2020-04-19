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
void icmp_ptb_build(struct buffer *buf, in_addr_t myip, uint16_t mtu)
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

  memmove(BPTR(buf) + sizeof(*hdr), hdr, RETURNED_LEN);

  hdr->ip.daddr = orig_hdr->ip.saddr;
  hdr->ip.saddr = htonl(myip);
  hdr->ip.protocol = OPENVPN_IPPROTO_ICMP;
  hdr->ip.ttl = ICMP_TTL;
  hdr->ip.frag_off = 0;

  hdr->icmp.type = OPENVPN_ICMP_DEST_UNREACH;
  hdr->icmp.code = OPENVPN_ICMP_FRAG_NEEDED;
  hdr->icmp.un.frag.mtu = htons(mtu);
  hdr->icmp.un.frag.__unused = 0;
  hdr->icmp.checksum = 0;
  hdr->icmp.checksum = htons(checksum(&hdr->icmp, RETURNED_LEN + sizeof (hdr->icmp)));

  buf_truncate(buf, RETURNED_LEN + sizeof(*hdr));
}
