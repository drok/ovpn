/*
 *  OpenVPN -- An application to securely tunnel IP networks
 *             over a single TCP/UDP port, with support for SSL/TLS-based
 *             session authentication and key exchange,
 *             packet encryption, packet authentication, and
 *             packet compression.
 *
 *  Copyright (C) 2002-2010 OpenVPN Technologies, Inc. <sales@openvpn.net>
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

#ifndef MTU_H
#define MTU_H

#include "buffer.h"

/*
 * 
 * Packet maninipulation routes such as encrypt, decrypt, compress, decompress
 * are passed a frame buffer that looks like this:
 *
 *    [extra_frame bytes] [mtu bytes] [extra_frame_bytes] [compression overflow bytes]
 *                         ^
 *                   Pointer passed to function points here so that routine
 *                   can make use of extra_frame bytes before pointer
 *                   to prepend headers, etc.
 *
 *    extra_frame bytes is large enough for all encryption related overhead.
 *
 *    mtu bytes will be the MTU size set in the ifconfig statement that configures
 *      the TUN or TAP device such as:
 *
 *      ifconfig $1 10.1.0.2 pointopoint 10.1.0.1 mtu 1450
 *
 *    Compression overflow bytes is the worst-case size expansion that would be
 *    expected if we tried to compress mtu + extra_frame bytes of uncompressible data.
 */

/*
 * Standard ethernet MTU
 */
#define ETHERNET_MTU       1500

/*
 * It is a fatal error if mtu is less than
 * this value for tun device.
 */
#define TUN_MTU_MIN        100

/*
 * Default MTU of network over which tunnel data will pass by TCP/UDP.
 */
#define LINK_MTU_DEFAULT   1500

/* Link MTU to initialize with, pre PMTU discovery.
 */
#define LINK_MTU_STARTUP   250

/* Initial Receive buffer size.
 * FIXME: Implement auto-resizing
 */
#define LINK_RECV_BUFSIZE_STARTUP  2000
/*
 * Default MTU of tunnel device.
 */
#define TUN_MTU_DEFAULT    1500

/*
 * MTU Defaults for TAP devices
 */
#define TAP_MTU_EXTRA_DEFAULT  32

/*
 * Default MSSFIX value, used for reducing TCP MTU size
 */
#define MSSFIX_DEFAULT     1450

/*
 * Alignment of payload data such as IP packet or
 * ethernet frame.
 */
#define PAYLOAD_ALIGN 4


/**************************************************************************/
/**
 * Packet geometry parameters.
 */

struct frame {
  bool is_init;
  size_t link_encapsulation;    /* IP + UDP header size, depends on runtime 
                                 * connection proto (ipv4/v6)
                                 */
  
  size_t tls_auth_size;         /* Size of AUTH message encapsulation,
                                 * includes opcode, hmac, packet_id, session_id,
                                 * and tls-auth.
                                 * depends on startup --tls-auth configuration
                                 */
  size_t crypto_headroom;       /* Size of DATA message encapsulation *header*
                                 * Includes opcode, hmac, and IV, 
                                 * Depends on startup 
                                 * --cipher, --iv
                                 * depends 
                                 */

  size_t crypto_overhead_sans_pad;
                                /* Size of DATA message encapsulation, including
                                 * header and block-size related padding.
                                 * Includes opcode, hmac, packetid, IV, but not
                                 * any block-size related padding.
                                 * Depends on startup 
                                 * --cipher, --replay, --iv
                                 */
  size_t crypto_alignment;        /**< Encryption block size. DATA payload is a
                                 * multiple of this block size.
                                 */

  int xxx_link_mtu;             /**< Maximum packet size to be sent over
                                 *   the external network interface. */

  int link_mtu;                 /**< Maximum packet size to be sent over
                                 *   the external network interface. */

  int link_mtu_dynamic;         /**< Dynamic MTU value for the external
                                 *   network interface. */

  int extra_frame;              /**< Maximum number of bytes that all
                                 *   processing steps together could add.
                                 *   @code
                                 *   frame.link_mtu = "socket MTU" - extra_frame;
                                 *   @endcode
                                 */

  int extra_buffer;             /**< Maximum number of bytes that
                                 *   processing steps could expand the
                                 *   internal work buffer.
                                 *
                                 *   This is used by the \link compression
                                 *   Data Channel Compression
                                 *   module\endlink to give enough working
                                 *   space for worst-case expansion of
                                 *   incompressible content. */

  int extra_tun;                /**< Maximum number of bytes in excess of
                                 *   the tun/tap MTU that might be read
                                 *   from or written to the virtual
                                 *   tun/tap network interface. */

  int extra_link;               /**< Maximum number of bytes in excess of
                                 *   external network interface's MTU that
                                 *   might be read from or written to it. */

  /*
   * Alignment control
   */
# define FRAME_HEADROOM_MARKER_DECRYPT     (1<<0)
# define FRAME_HEADROOM_MARKER_FRAGMENT    (1<<1)
# define FRAME_HEADROOM_MARKER_READ_LINK   (1<<2)
# define FRAME_HEADROOM_MARKER_READ_STREAM (1<<3)
  unsigned int align_flags;
  int align_adjust;
};

/* Routines which read struct frame should use the macros below */

/*
 * Overhead added to packet payload due to encapsulation
 */
#define EXTRA_FRAME(f)           ((f)->extra_frame)

/*
 * Delta between tun payload size and final TCP/UDP datagram size
 * (not including extra_link additions)
 */
#define TUN_LINK_DELTA(f)        ((f)->extra_frame + (f)->extra_tun)

/*
 * This is the size to "ifconfig" the tun or tap device.
 */
#define TUN_MTU_SIZE(f)          ((f)->link_mtu - TUN_LINK_DELTA(f))
#define TUN_MTU_SIZE_DYNAMIC(f)  ((f)->link_mtu_dynamic - TUN_LINK_DELTA(f))

/*
 * This is the maximum packet size that we need to be able to
 * read from or write to a tun or tap device.  For example,
 * a tap device ifconfiged to an MTU of 1200 might actually want
 * to return a packet size of 1214 on a read().
 */
#define PAYLOAD_SIZE(f)          ((f)->link_mtu - (f)->extra_frame)
#define PAYLOAD_SIZE_DYNAMIC(f)  ((f)->link_mtu_dynamic - (f)->extra_frame)

/*
 * Max size of a payload packet after encryption, compression, etc.
 * overhead is added.
 */
#define EXPANDED_SIZE(f)         ((f)->link_mtu)
#define EXPANDED_SIZE_DYNAMIC(f) ((f)->link_mtu_dynamic)
#define EXPANDED_SIZE_MIN(f)     (TUN_MTU_MIN + TUN_LINK_DELTA(f))

/*
 * These values are used as maximum size constraints
 * on read() or write() from TUN/TAP device or TCP/UDP port.
 */
#define MAX_RW_SIZE_TUN(f)       (PAYLOAD_SIZE(f))
#define MAX_RW_SIZE_LINK(f)      (EXPANDED_SIZE(f) + (f)->extra_link)

/*
 * Control buffer headroom allocations to allow for efficient prepending.
 */
#define FRAME_HEADROOM_BASE(f)     (TUN_LINK_DELTA(f) + (f)->extra_buffer + (f)->extra_link)
#define FRAME_HEADROOM(f)          frame_headroom(f, 0)
#define FRAME_HEADROOM_ADJ(f, fm)  frame_headroom(f, fm)


#define P_OPCODE_LEN                   1
#define ACK_SIZE(n) (sizeof (uint8_t) + ((n) ? SID_SIZE : 0) + sizeof (packet_id_type) * (n))


// #define LINK_ENCAPSULATION_OVERHEAD(proto) (datagram_overhead(proto))

/* The layers are as follows:
 * Maintainers, please document this as structs { }, and rewrite/remove the
 * scattered buf_prepends
 * 
 * IP               -
 * +-UDP            -
 *   +-DATA         - added by ssl.c: tls_post_encrypt()
 *                  - includes P_OPCODE
 *      +-PAYLOAD   - added by forward.c: encrypt_sign()
 *        +-FRAG    - added by fragment.c: fragment_prepend_flags()
 *                    includes optional startup configuration fragment_header_type.
 *           +-COMP - compression added by lzo.c lzo_compress()
 *                    includes optional startup/build configuration header "LZO_PREFIX"
 *              +-PING      - added by ping.c: check_ping_send_dowork()
 *                            includes 16-byte hardcoded magic string "ping_string"
 *              +-OCC       - added by occ.c: check_send_occ_msg_dowork()
 *                            includes 16-byte hardcoded magic string "occ_magic"
 *                            optional build/startup configuration + runtime conditions
 *                +-OP      - added by occ.c: check_send_occ_msg_dowork()
 *                            includes option strings, exit notification, buffer-size negotiation
 *
 *              +-QUEUE     - added by multi,c: multi_get_queue()
 *                            includes one IP packet with BCAST/MCAST dest.
 *              +-TRAFFIC   - added by forward.c: process_incoming_tun()
 *                            added by crypto.c: openvpn_encrypt()
 *                            optional startup config IV and/or packet_id
 *                            includes one IP packet received from TUN device.
 * 
 *                    
 *   |
 *   +-AUTH                 - added by ssl: write_control_auth()
 *                            includes P_OPCODE, session ID, optional runtime ACKs, 
 *                            optional startup configuration tls-auth HMAC.
 *                            *note* the HMAC covers P_OPCODE and session id, as
 *                            but the fields are reordered in swap_hmac()
 *
 *     +-RELIABLE           - added by reliable_mark_active_outgoing()
 *                            includes packet_id
 *       +-CONTROL          - added by ssl.c: key_state_read_ciphertext()
 *                            SSL data stream
 *       +-HARD_RESET       - scheduled by tls_session_init()
 *                            no data
 *       +-SOFT_RESET       - scheduled by key_state_init()
 *                            no data
 *       +-ACK              - scheduled by tls_process()
 *                            no data
 */

#include "session_id.h"
#include "packet_id.h"

/* 
 * All _ENCAPSULATION macros are with respect to MTU as used in RFCs, ie, IP
 * layer MTU.
 * Eg, LINK_ENCAPSULATION is the number of bytes the OS will add to encapsulate
 * a message written to a DGRAM socket into an IP packet. It includes UDP and IP
 * headers
 */

/* Number of encapsulation bytes added by layer4, transport layer, plus
 * write_control_auth() which adds on a copy of the buffer.
 */
#define RELIABLE_ENCAPSULATION(f,numacks) \
                (f)->link_encapsulation + \
                P_OPCODE_LEN + \
                SID_SIZE + \
                ACK_SIZE(numacks)


#define CONTROL_ENCAPSULATION(f,numacks) \
                (sizeof (packet_id_type) + \
                RELIABLE_ENCAPSULATION(f, numacks) + \
                (f)->tls_auth_size)

/* a PROBE is CONTROL with 0 acks */
#define PROBE_ENCAPSULATION(f)  CONTROL_ENCAPSULATION(f,0)

#define DATA_ENCAPSULATION(f) \
                (f)->link_encapsulation + \
                P_OPCODE_LEN + \
                SID_SIZE + \
                ((f)->crypto_overhead)


void
frame_init (struct frame *frame, int proto,
            size_t tls_auth_size,
            size_t crypto_headroom,
            size_t crypto_overhead,
            size_t crypto_alignment);

size_t inline
frame_get_control_payload_room (const struct frame *frame, int num_acks);

size_t inline
frame_get_probe_encapsulation (const struct frame *frame);

size_t inline
frame_get_reliable_encapsulation (const struct frame *frame, int num_acks);

size_t inline
frame_get_control_encapsulation (const struct frame *frame, int num_acks);

size_t inline
frame_get_link_encapsulation (const struct frame *frame);

size_t inline
frame_get_data_payload_room (const struct frame *frame);

size_t inline
frame_get_data_headroom (const struct frame *frame);

size_t inline
frame_get_data_overhead (const struct frame *frame, size_t datalen);

size_t inline
frame_get_data_alignment (const struct frame *frame, size_t datalen);

/*
 * Max size of a buffer used to build a packet for output to
 * the TCP/UDP port.
 */
#define BUF_SIZE(f)              (TUN_MTU_SIZE(f) + FRAME_HEADROOM_BASE(f) * 2)

/*
 * Function prototypes.
 */

void frame_finalize (struct frame *frame,
		     bool link_mtu_defined,
		     int link_mtu,
		     bool tun_mtu_defined,
		     int tun_mtu);

void frame_subtract_extra (struct frame *frame, const struct frame *src);

void frame_print (const struct frame *frame,
		  int level,
		  const char *prefix);

void set_mtu_discover_type (int sd, int mtu_type);
int translate_mtu_discover_type_name (const char *name);

/*
 * frame_set_mtu_dynamic and flags
 */

#define SET_MTU_TUN         (1<<0) /* use tun/tap rather than link sizing */
#define SET_MTU_UPPER_BOUND (1<<1) /* only decrease dynamic MTU */

void frame_set_mtu_dynamic (struct frame *frame, int mtu, unsigned int flags);
void frame_set_mtu (struct frame *frame, int mtu);

/*
 * allocate a buffer for socket or tun layer
 */
void alloc_buf_sock_tun (struct buffer *buf,
			 const struct frame *frame,
			 const bool tuntap_buffer,
			 const unsigned int align_mask);

/*
 * EXTENDED_SOCKET_ERROR_CAPABILITY functions -- print extra error info
 * on socket errors, such as PMTU size.  As of 2003.05.11, only works
 * on Linux 2.4+.
 */

#if EXTENDED_SOCKET_ERROR_CAPABILITY

void set_sock_extended_error_passing (int sd);
const char *format_extended_socket_error (int fd, int *mtu, struct gc_arena *gc);

#endif

/*
 * Calculate a starting offset into a buffer object, dealing with
 * headroom and alignment issues.
 */
static inline int
frame_headroom (const struct frame *f, const unsigned int flag_mask)
{
  const int offset = FRAME_HEADROOM_BASE (f);
  const int adjust = (flag_mask & f->align_flags) ? f->align_adjust : 0;
  const int delta = ((PAYLOAD_ALIGN << 24) - (offset + adjust)) & (PAYLOAD_ALIGN - 1);
  return offset + delta;
}

/*
 * frame member adjustment functions
 */

static inline void
frame_add_to_extra_frame (struct frame *frame, const int increment)
{
  frame->extra_frame += increment;
}

static inline void
frame_add_to_extra_tun (struct frame *frame, const int increment)
{
  frame->extra_tun += increment;
}

static inline void
frame_add_to_extra_link (struct frame *frame, const int increment)
{
  frame->extra_link += increment;
}

static inline void
frame_add_to_extra_buffer (struct frame *frame, const int increment)
{
  frame->extra_buffer += increment;
}

static inline void
frame_add_to_align_adjust (struct frame *frame, const int increment)
{
  frame->align_adjust += increment;
}

static inline void
frame_align_to_extra_frame (struct frame *frame)
{
  frame->align_adjust = frame->extra_frame + frame->extra_link;
}

static inline void
frame_or_align_flags (struct frame *frame, const unsigned int flag_mask)
{
  frame->align_flags |= flag_mask;
}

static inline bool
frame_defined (const struct frame *frame)
{
  return frame->link_mtu > 0;
}

#endif
