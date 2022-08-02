/*
 *  OpenVPN -- An application to securely tunnel IP networks
 *             over a single UDP port, with support for SSL/TLS-based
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

/*
 * These routines implement a reliability layer on top of UDP,
 * so that SSL/TLS can be run over UDP.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#elif defined(_MSC_VER)
#include "config-msvc.h"
#endif

#include "syshead.h"

#if defined(ENABLE_SSL)

#include "buffer.h"
#include "error.h"
#include "common.h"
#include "reliable.h"
#include "init.h"

#include "memdbg.h"

/*
 * verify that test - base < extent while allowing for base or test wraparound
 */
static inline bool
reliable_pid_in_range1 (const packet_id_type test,
			const packet_id_type base,
			const unsigned int extent)
{
  if (test >= base)
    {
      if (test - base < extent)
	return true;
    }
  else
    {
      if ((test+0x80000000u) - (base+0x80000000u) < extent)
	return true;
    }

  return false;
}

/*
 * verify that test < base + extent while allowing for base or test wraparound
 */
static inline bool
reliable_pid_in_range2 (const packet_id_type test,
			const packet_id_type base,
			const unsigned int extent)
{
  if (base + extent >= base)
    {
      if (test < base + extent)
	return true;
    }
  else
    {
      if ((test+0x80000000u) < (base+0x80000000u) + extent)
	return true;
    }

  return false;
}

/*
 * verify that p1 < p2  while allowing for p1 or p2 wraparound
 */
static inline bool
reliable_pid_lt (const packet_id_type p1,
		  const packet_id_type p2)
{
  return !reliable_pid_in_range1 (p1, p2, 0x80000000u);
}

/* check if a particular packet_id is present in ack */
static inline bool
reliable_ack_packet_id_present (struct reliable_ack *ack, packet_id_type pid)
{
  int i;
  for (i = 0; i < ack->len; ++i)
    if (ack->packet_id[i] == pid)
      return true;
  return false;
}

/* get a packet_id from buf */
bool
reliable_ack_read_packet_id (struct buffer *buf, packet_id_type *pid)
{
  packet_id_type net_pid;

  if (buf_read (buf, &net_pid, sizeof (net_pid)))
    {
      *pid = ntohpid (net_pid);
      dmsg (D_REL_DEBUG, "ACK read ID " packet_id_format " (buf->len=%d)",
	   (packet_id_print_type)*pid, buf->len);
      return true;
    }

  dmsg (D_REL_LOW, "ACK read ID FAILED (buf->len=%d)", buf->len);
  return false;
}

/* acknowledge a packet_id by adding it to a struct reliable_ack */
bool
reliable_ack_acknowledge_packet_id (struct reliable_ack *ack, packet_id_type pid)
{
  if (!reliable_ack_packet_id_present (ack, pid) && ack->len < RELIABLE_ACK_SIZE)
    {
      ack->packet_id[ack->len++] = pid;
      dmsg (D_REL_DEBUG, "ACK acknowledge ID " packet_id_format " (ack->len=%d)",
	   (packet_id_print_type)pid, ack->len);
      return true;
    }

  dmsg (D_REL_LOW, "ACK acknowledge ID " packet_id_format " FAILED (ack->len=%d)",
       (packet_id_print_type)pid, ack->len);
  return false;
}

/* read a packet ID acknowledgement record from buf into ack */
bool
reliable_ack_read (struct reliable_ack * ack,
		   struct buffer * buf, const struct session_id * sid)
{
  struct gc_arena gc = gc_new ();
  int i;
  uint8_t count;
  packet_id_type net_pid;
  packet_id_type pid;
  struct session_id session_id_remote;

  if (!buf_read (buf, &count, sizeof (count)))
    goto error;
  for (i = 0; i < count; ++i)
    {
      if (!buf_read (buf, &net_pid, sizeof (net_pid)))
	goto error;
      if (ack->len >= RELIABLE_ACK_SIZE)
	goto error;
      pid = ntohpid (net_pid);
      ack->packet_id[ack->len++] = pid;
    }
  if (count)
    {
      if (!session_id_read (&session_id_remote, buf))
	goto error;
      if (!session_id_defined (&session_id_remote) ||
	  !session_id_equal (&session_id_remote, sid))
	{
	  dmsg (D_REL_LOW,
	       "ACK read BAD SESSION-ID FROM REMOTE, local=%s, remote=%s",
	       session_id_print (sid, &gc), session_id_print (&session_id_remote, &gc));
	  goto error;
	}
    }
  gc_free (&gc);
  return true;

error:
  gc_free (&gc);
  return false;
}

/* write a packet ID acknowledgement record to buf, */
/* removing all acknowledged entries from ack */
bool
reliable_ack_write (struct reliable_ack * ack,
		    struct buffer * buf,
		    const struct session_id * sid, int max, bool prepend)
{
  int i, j;
  uint8_t n;
  struct buffer sub;

  n = ack->len;
  if (n > max)
    n = max;
  sub = buf_sub (buf, ACK_SIZE(n), prepend);
  if (!BDEF (&sub))
    goto error;
  ASSERT (buf_write (&sub, &n, sizeof (n)));
  for (i = 0; i < n; ++i)
    {
      packet_id_type pid = ack->packet_id[i];
      packet_id_type net_pid = htonpid (pid);
      ASSERT (buf_write (&sub, &net_pid, sizeof (net_pid)));
      dmsg (D_REL_DEBUG, "ACK write ID " packet_id_format " (ack->len=%d, n=%d)", (packet_id_print_type)pid, ack->len, n);
    }
  if (n)
    {
      ASSERT (session_id_defined (sid));
      ASSERT (session_id_write (sid, &sub));
      for (i = 0, j = n; j < ack->len;)
	ack->packet_id[i++] = ack->packet_id[j++];
      ack->len = i;
    }

  return true;

error:
  return false;
}

/* print a reliable ACK record coming off the wire */
const char *
reliable_ack_print (struct buffer *buf, bool verbose, struct gc_arena *gc)
{
  int i;
  uint8_t n_ack;
  struct session_id sid_ack;
  packet_id_type pid;
  struct buffer out = alloc_buf_gc (256, gc);

  buf_printf (&out, "[");
  if (!buf_read (buf, &n_ack, sizeof (n_ack)))
    goto done;
  for (i = 0; i < n_ack; ++i)
    {
      if (!buf_read (buf, &pid, sizeof (pid)))
	goto done;
      pid = ntohpid (pid);
      buf_printf (&out, " " packet_id_format, (packet_id_print_type)pid);
    }
  if (n_ack)
    {
      if (!session_id_read (&sid_ack, buf))
	goto done;
      if (verbose)
	buf_printf (&out, " sid=%s", session_id_print (&sid_ack, gc));
    }

 done:
  buf_printf (&out, " ]");
  return BSTR (&out);
}

/* Calculate the amount of space in bytes that are needed to transmit
 * a given number of acks withing a single frame.
 */
int
reliable_ack_get_frame_extra(int n_acks)
{
  return ACK_SIZE(n_acks);
}


void
reliable_set_cb_arg(struct send_reliable *rel, void *arg)
{
  rel->cb_arg = arg;
}

/*
 * struct reliable member functions.
 */

void
reliable_send_init (struct send_reliable *rel, int buf_size, int offset)
{
  int i;

  CLEAR (*rel);

  rel->offset = offset;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      e->buf = alloc_buf (buf_size);
      ASSERT (buf_init (&e->buf, offset));
    }
  plpmtud_init (&rel->pmtud_state, LINK_MTU_STARTUP);
}

void
reliable_rec_init (struct rec_reliable *rel, int buf_size)
{
  int i;

  CLEAR (*rel);

  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct rec_reliable_entry *e = &rel->array[i];
      e->buf = alloc_buf (buf_size);
      ASSERT (buf_init (&e->buf, 0));
    }
}

void
reliable_send_free (struct send_reliable *rel)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      free_buf (&e->buf);
    }
}

void
reliable_rec_free (struct rec_reliable *rel)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct rec_reliable_entry *e = &rel->array[i];
      free_buf (&e->buf);
    }
}

void
reliable_realloc (struct send_reliable *rel, int buf_size)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      realloc_buf(&rel->array[i].buf, buf_size);
    }
}

/* no active buffers? */
bool
reliable_empty (const struct send_reliable *rel)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct send_reliable_entry *e = &rel->array[i];
      if (e->active == REL_ACTIVE)
	return false;
    }
  return true;
}

bool
reliable_send_lost (struct send_reliable *rel, struct buffer *buf,
                    struct frame *frame)
{
  int i;
  bool done = false;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      if (buf->data == e->buf.data)
	{
          /* In this version of openvpn, only probes can be lost. */
          ASSERT (e->active == REL_PMTUD_PROBE);
          done = plpmtud_lostprobe (&rel->pmtud_state,
                 buf->len + frame_get_link_encapsulation(frame), true);
          /* only ACKED buffers can be used as PROBE, revert to ack
           when lost, so they can be reused for another probe */

          if (done)
            reliable_update_mtu(rel, frame, plpmtud_get_pmtu(&rel->pmtud_state));

          e->active = REL_ACKED;
          return done;
	}
    }
  ASSERT (0 && "Cannot lose an unknown buffer");
}

/* del acknowledged items from send buf */
void
reliable_send_purge (struct send_reliable *rel, struct reliable_ack *ack,
                     struct frame *frame)
{
  int i, j;
  for (i = 0; i < ack->len; ++i)
    {
      packet_id_type pid = ack->packet_id[i];
      for (j = 0; j < SIZE(rel->array); ++j)
	{
	  struct send_reliable_entry *e = &rel->array[j];
	  if (e->active >= REL_ACTIVE && e->packet_id == pid)
	    {
              if (e->active == REL_PMTUD_PROBE)
                {
                  unsigned int pmtu;
                  /* e->buf does not contain the auth data added by the auth layer in
                   * write_control_auth(), but contains the packet_id added by
                   * the reliable layer in reliable_mark_active_outgoing().
                   * compensate by adding to the acked size the IP, UDP and AUTH
                   * layer bytes, but not the packet_id
                   */
                  pmtu = plpmtud_ack (&rel->pmtud_state,
                                    e->buf.len + frame_get_link_encapsulation(frame));

                  reliable_update_mtu(rel, frame, pmtu);
                }
	      dmsg (D_REL_DEBUG,
		   "ACK received for pid %s" packet_id_format ", deleting from send buffer",
                   e->active == REL_PMTUD_PROBE ? "p" : "",
		   (packet_id_print_type)pid);
#if 0
	      /* DEBUGGING -- how close were we timing out on ACK failure and resending? */
	      {
		if (e->next_try)
		  {
		    const interval_t wake = e->next_try - now;
		    msg (M_INFO, "ACK " packet_id_format ", wake=%d", pid, wake);
		  }
	      }
#endif
             e->active = REL_ACKED;
	      break;
	    }
	}
    }
}

/* print the current sequence of active packet IDs */
static const char *
reliable_print_send_ids (const struct send_reliable *rel, struct gc_arena *gc)
{
  struct buffer out = alloc_buf_gc (256, gc);
  int i;

  buf_printf (&out, "[" packet_id_format "]", (packet_id_print_type)rel->packet_id);
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct send_reliable_entry *e = &rel->array[i];
      if (e->active >= REL_ACTIVE)
	buf_printf (&out, " %s" packet_id_format,
                 e->active == REL_PMTUD_PROBE ? "p" : "",
                 (packet_id_print_type)e->packet_id);
    }
  return BSTR (&out);
}

static const char *
reliable_print_rec_ids (const struct rec_reliable *rel, struct gc_arena *gc)
{
  struct buffer out = alloc_buf_gc (256, gc);
  int i;

  buf_printf (&out, "[" packet_id_format "]", (packet_id_print_type)rel->packet_id);
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct rec_reliable_entry *e = &rel->array[i];
      if (e->active)
	buf_printf (&out, " %s" packet_id_format,
                 e->active == REL_PMTUD_PROBE ? "p" : "",
                 (packet_id_print_type)e->packet_id);
    }
  return BSTR (&out);
}

/* true if at least one free buffer available */
bool
reliable_can_get (const struct rec_reliable *rel)
{
  struct gc_arena gc = gc_new ();
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct rec_reliable_entry *e = &rel->array[i];
      if (!e->active)
	return true;
    }
  dmsg (D_REL_LOW, "ACK no free receive buffer available: %s", reliable_print_rec_ids (rel, &gc));
  gc_free (&gc);
  return false;
}

/* make sure that incoming packet ID isn't a replay */
bool
reliable_not_replay (const struct rec_reliable *rel, packet_id_type id)
{
  struct gc_arena gc = gc_new ();
  int i;
  if (reliable_pid_lt (id, rel->packet_id))
    goto bad;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct rec_reliable_entry *e = &rel->array[i];
      if (e->active && e->packet_id == id)
	goto bad;
    }
  gc_free (&gc);
  return true;

 bad:
  dmsg (D_REL_DEBUG, "ACK " packet_id_format " is a replay: %s", (packet_id_print_type)id, reliable_print_rec_ids (rel, &gc));
  gc_free (&gc);
  return false;
}

/* make sure that incoming packet ID won't deadlock the receive buffer */
bool
reliable_wont_break_sequentiality (const struct rec_reliable *rel, packet_id_type id)
{
  struct gc_arena gc = gc_new ();

  const int ret = reliable_pid_in_range2 (id, rel->packet_id, SIZE(rel->array));

  if (!ret)
    {
      dmsg (D_REL_LOW, "ACK " packet_id_format " breaks sequentiality: %s",
	   (packet_id_print_type)id, reliable_print_rec_ids (rel, &gc));
    }

  dmsg (D_REL_DEBUG, "ACK RWBS rel->size=%zu rel->packet_id=%08x id=%08x ret=%d\n", SIZE(rel->array), rel->packet_id, id, ret);

  gc_free (&gc);
  return ret;
}

/* grab a free buffer */
struct buffer *
reliable_get_rec_buf (struct rec_reliable *rel)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct rec_reliable_entry *e = &rel->array[i];
      if (!e->active)
	{
	  ASSERT (buf_init (&e->buf, 0));
	  return &e->buf;
	}
    }
  return NULL;
}

/* grab a free buffer, fail if buffer clogged by unacknowledged low packet IDs
 * Will reuse an ACKED buffer that is still in ackable range.
 */
struct buffer *
reliable_get_buf_output_sequenced (struct send_reliable *rel)
{
  unsigned int i;
  unsigned int freshest_ack_age = SIZE(rel->array);
  struct buffer *ret = NULL;

  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];

      if (e->active >= REL_ACTIVE)
	{
          ASSERT (rel->packet_id - e->packet_id <= SIZE(rel->array) &&
              "No packets older than RELIABLE_N_SEND_BUFFERS can linger in the resend queue");
          if (rel->packet_id - e->packet_id == SIZE(rel->array))
            return NULL;
	}
      else if (e->active == REL_ACKED)
        {
          /* Use up freshest ACKED buffers first, so if they're needed for PMTU
           * probing, reliable traffic is not held up until the probe is
           * resolved.
           * This leaves the other, older ACKED buffers available for reliable
           * traffic.
           */
          if (rel->packet_id - e->packet_id <= freshest_ack_age)
            {
              ret = &e->buf;
              freshest_ack_age = rel->packet_id - e->packet_id;
            }
          else if (ret == NULL)
            {
              ret = &e->buf;
              e->packet_id = rel->packet_id - freshest_ack_age;
            }
        }
      else if (ret == NULL)
        ret = &e->buf;
    }

  if (ret != NULL)
    {
      bool success = buf_init (ret, rel->offset);
      ASSERT (success);
#if 0
      FIXME:
                     
# /mnt/build/radu/ovpn.nb/src/openvpn/openvpn --config client.conf --setenv blackhole true --setenv server_rfc4821 true --setenv client_rfc4821 true --setenv pmtu 1430 --setenv blackhole true --setenv suitekey sigterm/5515  --remote 192.168.254.98 --verb 9
Mon May 25 08:01:23 2020 us=169795 Current Parameter Settings:
Mon May 25 08:01:23 2020 us=169926   config = 'client.conf'
Mon May 25 08:01:23 2020 us=169946   mode = 0
Mon May 25 08:01:23 2020 us=169958   persist_config = DISABLED
Mon May 25 08:01:23 2020 us=169969   persist_mode = 1
Mon May 25 08:01:23 2020 us=169979   show_ciphers = DISABLED
Mon May 25 08:01:23 2020 us=169989   show_digests = DISABLED
Mon May 25 08:01:23 2020 us=169999   show_engines = DISABLED
Mon May 25 08:01:23 2020 us=170009   genkey = DISABLED
Mon May 25 08:01:23 2020 us=170019   key_pass_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170032   show_tls_ciphers = DISABLED
Mon May 25 08:01:23 2020 us=170042 Connection profiles [default]:
Mon May 25 08:01:23 2020 us=170055   proto = udp
Mon May 25 08:01:23 2020 us=170065   local = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170075   local_port = 0
Mon May 25 08:01:23 2020 us=170085   remote = '192.168.254.98'
Mon May 25 08:01:23 2020 us=170096   remote_port = 1194
Mon May 25 08:01:23 2020 us=170106   remote_float = DISABLED
Mon May 25 08:01:23 2020 us=170116   bind_defined = DISABLED
Mon May 25 08:01:23 2020 us=170126   bind_local = DISABLED
Mon May 25 08:01:23 2020 us=170136   connect_retry_seconds = 5
Mon May 25 08:01:23 2020 us=170146   connect_timeout = 10
Mon May 25 08:01:23 2020 us=170157   connect_retry_max = 0
Mon May 25 08:01:23 2020 us=170167   tun_mtu = 0
Mon May 25 08:01:23 2020 us=170200   tun_mtu_defined = DISABLED
Mon May 25 08:01:23 2020 us=170211   UNUSED_tun_mtu_extra = 0
Mon May 25 08:01:23 2020 us=170221   UNUSED_tun_mtu_extra_defined = DISABLED
Mon May 25 08:01:23 2020 us=170231   enable_fragment = DISABLED
Mon May 25 08:01:23 2020 us=170241   enable_mssfix = ENABLED
Mon May 25 08:01:23 2020 us=170252   explicit_exit_notification = 0
Mon May 25 08:01:23 2020 us=170278 Connection profiles END
Mon May 25 08:01:23 2020 us=170291   remote_random = DISABLED
Mon May 25 08:01:23 2020 us=170301   ipchange = './test.sh'
Mon May 25 08:01:23 2020 us=170311   dev = 'tunc10'
Mon May 25 08:01:23 2020 us=170321   dev_type = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170332   dev_node = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170342   lladdr = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170352   topology = 1
Mon May 25 08:01:23 2020 us=170361   tun_ipv6 = DISABLED
Mon May 25 08:01:23 2020 us=170371   ifconfig_local = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170382   ifconfig_remote_netmask = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170392   ifconfig_noexec = DISABLED
Mon May 25 08:01:23 2020 us=170402   ifconfig_nowarn = DISABLED
Mon May 25 08:01:23 2020 us=170412   ifconfig_ipv6_local = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170422   ifconfig_ipv6_netbits = 0
Mon May 25 08:01:23 2020 us=170432   ifconfig_ipv6_remote = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170442   shaper = 0
Mon May 25 08:01:23 2020 us=170452   mlock = DISABLED
Mon May 25 08:01:23 2020 us=170462   keepalive_ping = 0
Mon May 25 08:01:23 2020 us=170472   keepalive_timeout = 0
Mon May 25 08:01:23 2020 us=170606   inactivity_timeout = 0
Mon May 25 08:01:23 2020 us=170624   ping_send_timeout = 0
Mon May 25 08:01:23 2020 us=170634   ping_rec_timeout = 0
Mon May 25 08:01:23 2020 us=170644   ping_rec_timeout_action = 2
Mon May 25 08:01:23 2020 us=170655   ping_timer_remote = DISABLED
Mon May 25 08:01:23 2020 us=170666   remap_sigusr1 = 0
Mon May 25 08:01:23 2020 us=170676   persist_tun = ENABLED
Mon May 25 08:01:23 2020 us=170686   persist_local_ip = DISABLED
Mon May 25 08:01:23 2020 us=170696   persist_remote_ip = DISABLED
Mon May 25 08:01:23 2020 us=170706   persist_key = DISABLED
Mon May 25 08:01:23 2020 us=170716   passtos = DISABLED
Mon May 25 08:01:23 2020 us=170726   resolve_retry_seconds = 1000000000
Mon May 25 08:01:23 2020 us=170736   username = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170746   groupname = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170756   chroot_dir = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170766   cd_dir = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170776   writepid = 'clientpid'
Mon May 25 08:01:23 2020 us=170786   up_script = './test.sh'
Mon May 25 08:01:23 2020 us=170795   down_script = './test.sh'
Mon May 25 08:01:23 2020 us=170805   down_pre = DISABLED
Mon May 25 08:01:23 2020 us=170815   up_restart = DISABLED
Mon May 25 08:01:23 2020 us=170825   up_delay = DISABLED
Mon May 25 08:01:23 2020 us=170835   daemon = DISABLED
Mon May 25 08:01:23 2020 us=170845   inetd = 0
Mon May 25 08:01:23 2020 us=170855   log = DISABLED
Mon May 25 08:01:23 2020 us=170865   suppress_timestamps = DISABLED
Mon May 25 08:01:23 2020 us=170879   nice = 0
Mon May 25 08:01:23 2020 us=170889   verbosity = 9
Mon May 25 08:01:23 2020 us=170899   mute = 0
Mon May 25 08:01:23 2020 us=170909   gremlin = 0
Mon May 25 08:01:23 2020 us=170919   status_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=170929   status_file_version = 1
Mon May 25 08:01:23 2020 us=170940   status_file_update_freq = 60
Mon May 25 08:01:23 2020 us=170950   occ = ENABLED
Mon May 25 08:01:23 2020 us=170960   rcvbuf = 0
Mon May 25 08:01:23 2020 us=170970   sndbuf = 0
Mon May 25 08:01:23 2020 us=170980   mark = 0
Mon May 25 08:01:23 2020 us=170989   sockflags = 0
Mon May 25 08:01:23 2020 us=170999   fast_io = DISABLED
Mon May 25 08:01:23 2020 us=171009   lzo = 0
Mon May 25 08:01:23 2020 us=171019   route_script = './test.sh'
Mon May 25 08:01:23 2020 us=171029   route_default_gateway = '[UNDEF]'
Mon May 25 08:01:23 2020 us=171039   route_default_metric = 0
Mon May 25 08:01:23 2020 us=171112   route_noexec = DISABLED
Mon May 25 08:01:23 2020 us=171190   route_delay = 0
Mon May 25 08:01:23 2020 us=171206   route_delay_window = 30
Mon May 25 08:01:23 2020 us=171217   route_delay_defined = DISABLED
Mon May 25 08:01:23 2020 us=171228   route_nopull = DISABLED
Mon May 25 08:01:23 2020 us=171238   route_gateway_via_dhcp = DISABLED
Mon May 25 08:01:23 2020 us=171249   max_routes = 100
Mon May 25 08:01:23 2020 us=171259   allow_pull_fqdn = DISABLED
Mon May 25 08:01:23 2020 us=171277   [redirect_default_gateway local=1]
Mon May 25 08:01:23 2020 us=171288   shared_secret_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=171298   key_direction = 0
Mon May 25 08:01:23 2020 us=171308   ciphername_defined = ENABLED
Mon May 25 08:01:23 2020 us=171342   ciphername = 'BF-CBC'
Mon May 25 08:01:23 2020 us=171356   authname_defined = ENABLED
Mon May 25 08:01:23 2020 us=171366   authname = 'SHA1'
Mon May 25 08:01:23 2020 us=171399   prng_hash = 'SHA1'
Mon May 25 08:01:23 2020 us=171411   prng_nonce_secret_len = 16
Mon May 25 08:01:23 2020 us=171576   keysize = 0
Mon May 25 08:01:23 2020 us=171618   engine = DISABLED
Mon May 25 08:01:23 2020 us=171629   replay = ENABLED
Mon May 25 08:01:23 2020 us=171660   mute_replay_warnings = DISABLED
Mon May 25 08:01:23 2020 us=171673   replay_window = 64
Mon May 25 08:01:23 2020 us=171717   replay_time = 15
Mon May 25 08:01:23 2020 us=171752   packet_id_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=171765   use_iv = ENABLED
Mon May 25 08:01:23 2020 us=171796   test_crypto = DISABLED
Mon May 25 08:01:23 2020 us=171809   tls_server = DISABLED
Mon May 25 08:01:23 2020 us=171840   tls_client = ENABLED
Mon May 25 08:01:23 2020 us=171886   key_method = 2
Mon May 25 08:01:23 2020 us=171916   ca_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=171932   ca_path = '/etc/ssl/private/vpn_client.peers'
Mon May 25 08:01:23 2020 us=171943   dh_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=171993   cert_file = '/etc/ssl/private/vpn_client-cert.pem'
Mon May 25 08:01:23 2020 us=172008   extra_certs_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172049   priv_key_file = '/etc/ssl/private/vpn_client-key.pem'
Mon May 25 08:01:23 2020 us=172100   pkcs12_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172114   cipher_list = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172124   tls_verify = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172134   tls_export_cert = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172144   verify_x509_type = 0
Mon May 25 08:01:23 2020 us=172154   verify_x509_name = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172164   crl_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172174   ns_cert_type = 0
Mon May 25 08:01:23 2020 us=172183   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172193   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172203   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172213   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172289   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172313   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172323   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172333   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172343   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172381   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172391   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172476   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172599   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172617   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172627   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172637   remote_cert_ku[i] = 0
Mon May 25 08:01:23 2020 us=172647   remote_cert_eku = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172657   ssl_flags = 0
Mon May 25 08:01:23 2020 us=172667   tls_timeout = 2
Mon May 25 08:01:23 2020 us=172678   renegotiate_bytes = -1
Mon May 25 08:01:23 2020 us=172724   renegotiate_packets = 0
Mon May 25 08:01:23 2020 us=172737   renegotiate_seconds = 3600
Mon May 25 08:01:23 2020 us=172747   handshake_window = 16
Mon May 25 08:01:23 2020 us=172778   transition_window = 3600
Mon May 25 08:01:23 2020 us=172791   single_session = DISABLED
Mon May 25 08:01:23 2020 us=172802   push_peer_info = DISABLED
Mon May 25 08:01:23 2020 us=172812   tls_exit = DISABLED
Mon May 25 08:01:23 2020 us=172865   tls_auth_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=172914   server_network = 0.0.0.0
Mon May 25 08:01:23 2020 us=172932   server_netmask = 0.0.0.0
Mon May 25 08:01:23 2020 us=172987   server_network_ipv6 = ::
Mon May 25 08:01:23 2020 us=173026   server_netbits_ipv6 = 0
Mon May 25 08:01:23 2020 us=173062   server_bridge_ip = 0.0.0.0
Mon May 25 08:01:23 2020 us=173096   server_bridge_netmask = 0.0.0.0
Mon May 25 08:01:23 2020 us=173111   server_bridge_pool_start = 0.0.0.0
Mon May 25 08:01:23 2020 us=173176   server_bridge_pool_end = 0.0.0.0
Mon May 25 08:01:23 2020 us=173192   ifconfig_pool_defined = DISABLED
Mon May 25 08:01:23 2020 us=173223   ifconfig_pool_start = 0.0.0.0
Mon May 25 08:01:23 2020 us=173240   ifconfig_pool_end = 0.0.0.0
Mon May 25 08:01:23 2020 us=173273   ifconfig_pool_netmask = 0.0.0.0
Mon May 25 08:01:23 2020 us=173286   ifconfig_pool_persist_filename = '[UNDEF]'
Mon May 25 08:01:23 2020 us=173296   ifconfig_pool_persist_refresh_freq = 600
Mon May 25 08:01:23 2020 us=173345   ifconfig_ipv6_pool_defined = DISABLED
Mon May 25 08:01:23 2020 us=173381   ifconfig_ipv6_pool_base = ::
Mon May 25 08:01:23 2020 us=173415   ifconfig_ipv6_pool_netbits = 0
Mon May 25 08:01:23 2020 us=173501   n_bcast_buf = 256
Mon May 25 08:01:23 2020 us=173540   tcp_queue_limit = 64
Mon May 25 08:01:23 2020 us=173663   real_hash_size = 256
Mon May 25 08:01:23 2020 us=173727   virtual_hash_size = 256
Mon May 25 08:01:23 2020 us=173762   client_connect_script = '[UNDEF]'
Mon May 25 08:01:23 2020 us=173774   learn_address_script = '[UNDEF]'
Mon May 25 08:01:23 2020 us=173784   client_disconnect_script = '[UNDEF]'
Mon May 25 08:01:23 2020 us=173829   client_config_dir = '[UNDEF]'
Mon May 25 08:01:23 2020 us=173896   ccd_exclusive = DISABLED
Mon May 25 08:01:23 2020 us=173910   tmp_dir = '/tmp'
Mon May 25 08:01:23 2020 us=173920   push_ifconfig_defined = DISABLED
Mon May 25 08:01:23 2020 us=173932   push_ifconfig_local = 0.0.0.0
Mon May 25 08:01:23 2020 us=173944   push_ifconfig_remote_netmask = 0.0.0.0
Mon May 25 08:01:23 2020 us=173954   push_ifconfig_ipv6_defined = DISABLED
Mon May 25 08:01:23 2020 us=173966   push_ifconfig_ipv6_local = ::/0
Mon May 25 08:01:23 2020 us=173977   push_ifconfig_ipv6_remote = ::
Mon May 25 08:01:23 2020 us=173987   enable_c2c = DISABLED
Mon May 25 08:01:23 2020 us=173997   duplicate_cn = DISABLED
Mon May 25 08:01:23 2020 us=174007   cf_max = 0
Mon May 25 08:01:23 2020 us=174017   cf_per = 0
Mon May 25 08:01:23 2020 us=174027   max_clients = 1024
Mon May 25 08:01:23 2020 us=174037   max_routes_per_client = 256
Mon May 25 08:01:23 2020 us=174047   auth_user_pass_verify_script = '[UNDEF]'
Mon May 25 08:01:23 2020 us=174058   auth_user_pass_verify_script_via_file = DISABLED
Mon May 25 08:01:23 2020 us=174069   client = ENABLED
Mon May 25 08:01:23 2020 us=174080   pull = ENABLED
Mon May 25 08:01:23 2020 us=174090   auth_user_pass_file = '[UNDEF]'
Mon May 25 08:01:23 2020 us=174107 OpenVPN 2.3.18 i686-redhat-linux-gnu [SSL (OpenSSL)] [LZO] [EPOLL] [MH] [IPv6] [RFC4821] built on May 24 2020
Mon May 25 08:01:23 2020 us=174127 library versions: OpenSSL 1.0.1e-fips 11 Feb 2013, LZO 2.03
Mon May 25 08:01:23 2020 us=174741 WARNING: No server certificate verification method has been enabled.  See http://openvpn.net/howto.html#mitm for more info.
Mon May 25 08:01:23 2020 us=174813 NOTE: the current --script-security setting may allow this configuration to call user-defined scripts
Mon May 25 08:01:23 2020 us=174899 PO_INIT maxevents=4 flags=0x00000002
Mon May 25 08:01:23 2020 us=175957 WARNING: experimental option --capath /etc/ssl/private/vpn_client.peers
Mon May 25 08:01:23 2020 us=176133 PRNG init md=SHA1 size=36
Mon May 25 08:01:23 2020 us=176181 Frame Init Config: [ TLS-AUTH:0 LHR:0 ]
Mon May 25 08:01:23 2020 us=176214 Frame Init Crypto(BF-CBC): [ TLS-AUTH:0 LHR:0 CHR:4 COH:32 CA:8 C:0 F:0 PI:0 ]
Mon May 25 08:01:23 2020 us=176253 Socket Buffers: R=[133120->133120] S=[133120->133120]
Mon May 25 08:01:23 2020 us=176280 RESOLVE_REMOTE flags=0x0101 phase=1 rrs=0 sig=-1 status=0
Mon May 25 08:01:23 2020 us=176346 UDPv4 link local: [undef]
Mon May 25 08:01:23 2020 us=176368 UDPv4 link remote: [AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=176385 Frame Init Link: [ TLS-AUTH:0 LHR:0 PMTU:1500 P:28 CHR:4 COH:32 CA:8 C:0 F:0 PI:0 ]
Mon May 25 08:01:23 2020 us=176398 TLS: tls_session_init: entry
Mon May 25 08:01:23 2020 us=176448 PID packet_id_init tcp_mode=0 seq_backtrack=64 time_backtrack=15
Mon May 25 08:01:23 2020 us=176506 PMTUD: Init MTU Discovery, start at 250
Mon May 25 08:01:23 2020 us=178831 PID packet_id_init tcp_mode=0 seq_backtrack=64 time_backtrack=15
Mon May 25 08:01:23 2020 us=178892 TLS: tls_session_init: new session object, sid=9ed8360c d8c6d91d
Mon May 25 08:01:23 2020 us=178910 TLS: tls_session_init: entry
Mon May 25 08:01:23 2020 us=178929 PID packet_id_init tcp_mode=0 seq_backtrack=64 time_backtrack=15
Mon May 25 08:01:23 2020 us=178964 PMTUD: Init MTU Discovery, start at 250
Mon May 25 08:01:23 2020 us=179580 PID packet_id_init tcp_mode=0 seq_backtrack=64 time_backtrack=15
Mon May 25 08:01:23 2020 us=179612 TLS: tls_session_init: new session object, sid=56f52287 28dc5db1
Mon May 25 08:01:23 2020 us=179629 do_init_timers > event_timeout_init &c->c2.server_poll_interval at now+c->options.server_poll_timeout (+2s)
Mon May 25 08:01:23 2020 us=179641 PMTUD: Starting PMTUD timer --------------------
Mon May 25 08:01:23 2020 us=179679 do_init_timers > event_timeout_init &c->c2.pmtud_interval at now+PMTUD_INTERVAL (+4s)
Mon May 25 08:01:23 2020 us=179767 check_add_routes > event_timeout_trigger &c->c2.route_wakeup &c->c2.timeval=604800.000000s ->  604800.000000s retry=-1
Mon May 25 08:01:23 2020 us=179807 check_server_poll_timeout > event_timeout_trigger &c->c2.server_poll_interval &c->c2.timeval=604800.000000s ->  WANTS WAKEUP in  2.000000s retry=-1
Mon May 25 08:01:23 2020 us=179914 check_pmtud > event_timeout_trigger &c->c2.pmtud_interval &c->c2.timeval=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:23 2020 us=179993 TIMER: coarse timer wakeup 2 seconds
Mon May 25 08:01:23 2020 us=180013 check_tls > event_timeout_trigger &c->c2.tls_wakeup &tmp=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:23 2020 us=180152 TLS: tls_multi_process: i=0 state=S_INITIAL, mysid=9ed8360c d8c6d91d, stored-sid=00000000 00000000, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=180239 TLS: tls_process: chg=0 ks=S_INITIAL lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:23 2020 us=180312 ACK mark active outgoing ID 1
Mon May 25 08:01:23 2020 us=180384 STATE S_PRE_START
Mon May 25 08:01:23 2020 us=180403 TLS: Initial Handshake, sid=9ed8360c d8c6d91d
Mon May 25 08:01:23 2020 us=180418 ACK reliable_can_send active=1 current=1 current_probe=0 resend=0 can_probe=0 : [2] 1
Mon May 25 08:01:23 2020 us=180429 ACK reliable_send ID 1 (size=4 to=2)
Mon May 25 08:01:23 2020 us=180446 Reliable -> TCP/UDP
Mon May 25 08:01:23 2020 us=180458 ACK reliable_send_timeout 2 [2] 1
Mon May 25 08:01:23 2020 us=180627 TLS: tls_process: timeout set to 2
Mon May 25 08:01:23 2020 us=180708 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=180734 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=180776 check_tls_dowork > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+2s)
Mon May 25 08:01:23 2020 us=180846 check_tls_dowork > event_timeout_trigger &c->c2.tls_wakeup &c->c2.timeval=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:23 2020 us=180865 check_fragment > event_timeout_trigger &c->c2.fragment_interval &tmp=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:23 2020 us=180938 UDPv4 WRITE [14] to [AF_INET]192.168.254.98:1194: P_CONTROL_HARD_RESET_CLIENT_V2 kid=0 sid=9ed8360c d8c6d91d [ ] pid=1 DATA
Mon May 25 08:01:23 2020 us=181147 UDPv4 write returned 14
Mon May 25 08:01:23 2020 us=181186 TLS: tls_multi_process: i=0 state=S_PRE_START, mysid=9ed8360c d8c6d91d, stored-sid=00000000 00000000, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=181200 TLS: tls_process: chg=0 ks=S_PRE_START lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:23 2020 us=181217 ACK reliable_can_send active=1 current=0 current_probe=0 resend=0 can_probe=0 : [2] 1
Mon May 25 08:01:23 2020 us=181229 ACK reliable_send_timeout 2 [2] 1
Mon May 25 08:01:23 2020 us=181240 TLS: tls_process: timeout set to 2
Mon May 25 08:01:23 2020 us=181275 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=181299 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=181312 process_outgoing_link > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+2s)
Mon May 25 08:01:23 2020 us=181331 PO_CTL rwflags=0x0001 ev=3 arg=0x080f2c04
Mon May 25 08:01:23 2020 us=181348 I/O WAIT T?|T?|SR|Sw [2.000000s]
Mon May 25 08:01:23 2020 us=182731 PO_WAIT[0,0] fd=3 rev=0x00000001 rwflags=0x0001 arg=0x080f2c04
Mon May 25 08:01:23 2020 us=182813  event_wait returned 1
Mon May 25 08:01:23 2020 us=182849 I/O WAIT status=0x0001
Mon May 25 08:01:23 2020 us=182905 UDPv4 read returned 26
Mon May 25 08:01:23 2020 us=182972 UDPv4 READ [26] from [AF_INET]192.168.254.98:1194: P_CONTROL_HARD_RESET_SERVER_V2 kid=0 sid=44c533ff 05d950ca [ 1 sid=9ed8360c d8c6d91d ] pid=0 DATA
Mon May 25 08:01:23 2020 us=183000 TLS: control channel, op=P_CONTROL_HARD_RESET_SERVER_V2, IP=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=183028 TLS: initial packet test, i=0 state=S_PRE_START, mysid=9ed8360c d8c6d91d, rec-sid=44c533ff 05d950ca, rec-ip=[AF_INET]192.168.254.98:1194, stored-sid=00000000 00000000, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=183143 TLS: initial packet test, i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, rec-sid=44c533ff 05d950ca, rec-ip=[AF_INET]192.168.254.98:1194, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=183188 TLS: initial packet test, i=2 state=S_UNDEF, mysid=00000000 00000000, rec-sid=44c533ff 05d950ca, rec-ip=[AF_INET]192.168.254.98:1194, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=183240 TLS: Initial packet from [AF_INET]192.168.254.98:1194, sid=44c533ff 05d950ca
Mon May 25 08:01:23 2020 us=183262 TLS: received control channel packet s#=0 sid=44c533ff 05d950ca
Mon May 25 08:01:23 2020 us=183300 Peer quirks (will workaround): UNRELIABLE_RELIABLE
Mon May 25 08:01:23 2020 us=183316 ACK received for pid 1, deleting from send buffer
Mon May 25 08:01:23 2020 us=183328 ACK read ID 0 (buf->len=0)
Mon May 25 08:01:23 2020 us=183366 ACK RWBS rel->size=8 rel->packet_id=00000000 id=00000000 ret=1

Mon May 25 08:01:23 2020 us=183379 ACK mark active incoming ID 0
Mon May 25 08:01:23 2020 us=183411 ACK acknowledge ID 0 (ack->len=1)
Mon May 25 08:01:23 2020 us=183533 Local Options String: 'V4,dev-type tun,link-mtu 1500,tun-mtu 1431,proto UDPv4,cipher BF-CBC,auth SHA1,keysize 128,key-method 2,tls-client'
Mon May 25 08:01:23 2020 us=183694 Expected Remote Options String: 'V4,dev-type tun,link-mtu 1500,tun-mtu 1431,proto UDPv4,cipher BF-CBC,auth SHA1,keysize 128,key-method 2,tls-server'
Mon May 25 08:01:23 2020 us=183762 Local Options hash (VER=V4): 'f618f4bb'
Mon May 25 08:01:23 2020 us=183823 Expected Remote Options hash (VER=V4): '91a88bfc'
Mon May 25 08:01:23 2020 us=183852 TLS: tls_multi_process: i=0 state=S_PRE_START, mysid=9ed8360c d8c6d91d, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=183866 TLS: tls_process: chg=0 ks=S_PRE_START lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:23 2020 us=183878 Incoming Ciphertext -> TLS
Mon May 25 08:01:23 2020 us=183889 STATE S_START
Mon May 25 08:01:23 2020 us=183921 ACK reliable_can_send active=0 current=0 current_probe=0 resend=0 can_probe=0 : [2]
Mon May 25 08:01:23 2020 us=183937 TLS: tls_process: chg=1 ks=S_START lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:23 2020 us=184029 SSL state (connect): before/connect initialization
Mon May 25 08:01:23 2020 us=184109 SSL state (connect): SSLv2/v3 write client hello A
Mon May 25 08:01:23 2020 us=184156 STATE S_SENT_KEY
Mon May 25 08:01:23 2020 us=184179 BIO read tls_read_ciphertext 205 bytes
Mon May 25 08:01:23 2020 us=184192 ACK mark active outgoing ID 2
Mon May 25 08:01:23 2020 us=184203 Outgoing Ciphertext -> Reliable (+1 acks)
Mon May 25 08:01:23 2020 us=184216 ACK reliable_can_send active=1 current=1 current_probe=0 resend=0 can_probe=0 : [3] 2
Mon May 25 08:01:23 2020 us=184228 ACK reliable_send ID 2 (size=209 to=2)
Mon May 25 08:01:23 2020 us=184240 ACK write ID 0 (ack->len=1, n=1)
Mon May 25 08:01:23 2020 us=184251 Reliable -> TCP/UDP
Mon May 25 08:01:23 2020 us=184263 ACK reliable_send_timeout 2 [3] 2
Mon May 25 08:01:23 2020 us=184273 TLS: tls_process: timeout set to 2
Mon May 25 08:01:23 2020 us=184293 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=184350 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=184398 tls_multi_process_dowork > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+2s)
Mon May 25 08:01:23 2020 us=184628 process_io > event_timeout_trigger &c->c2.tls_wakeup &c->c2.timeval=1.983472s ->  1.983472s retry=-1
Mon May 25 08:01:23 2020 us=184802 UDPv4 WRITE [231] to [AF_INET]192.168.254.98:1194: P_CONTROL_V1 kid=0 sid=9ed8360c d8c6d91d [ 0 sid=44c533ff 05d950ca ] pid=2 DATA 16030100 c8010000 c403035e cbc1a3f8 bd01ebb8 ff16d3c4 a1e409a4 ff84ff5[more...]
Mon May 25 08:01:23 2020 us=184915 UDPv4 write returned 231
Mon May 25 08:01:23 2020 us=184953 TLS: tls_multi_process: i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=184967 TLS: tls_process: chg=0 ks=S_SENT_KEY lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:23 2020 us=184998 ACK reliable_can_send active=1 current=0 current_probe=0 resend=0 can_probe=0 : [3] 2
Mon May 25 08:01:23 2020 us=185012 ACK reliable_send_timeout 2 [3] 2
Mon May 25 08:01:23 2020 us=185023 TLS: tls_process: timeout set to 2
Mon May 25 08:01:23 2020 us=185042 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=185060 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=185076 process_outgoing_link > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+2s)
Mon May 25 08:01:23 2020 us=185091 PO_CTL rwflags=0x0001 ev=3 arg=0x080f2c04
Mon May 25 08:01:23 2020 us=185108 I/O WAIT T?|T?|SR|Sw [1.983472s]
Mon May 25 08:01:23 2020 us=185851 PO_WAIT[0,0] fd=3 rev=0x00000001 rwflags=0x0001 arg=0x080f2c04
Mon May 25 08:01:23 2020 us=185882  event_wait returned 1
Mon May 25 08:01:23 2020 us=185893 I/O WAIT status=0x0001
Mon May 25 08:01:23 2020 us=185911 UDPv4 read returned 22
Mon May 25 08:01:23 2020 us=185939 UDPv4 READ [22] from [AF_INET]192.168.254.98:1194: P_ACK_V1 kid=0 sid=44c533ff 05d950ca [ 2 sid=9ed8360c d8c6d91d ]
Mon May 25 08:01:23 2020 us=186001 TLS: control channel, op=P_ACK_V1, IP=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=186051 TLS: initial packet test, i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, rec-sid=44c533ff 05d950ca, rec-ip=[AF_INET]192.168.254.98:1194, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=186094 TLS: found match, session[0], sid=44c533ff 05d950ca
Mon May 25 08:01:23 2020 us=186109 TLS: received control channel packet s#=0 sid=44c533ff 05d950ca
Mon May 25 08:01:23 2020 us=186178 ACK received for pid 2, deleting from send buffer
Mon May 25 08:01:23 2020 us=186212 TLS: tls_multi_process: i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:23 2020 us=186227 TLS: tls_process: chg=0 ks=S_SENT_KEY lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:23 2020 us=186256 ACK reliable_can_send active=0 current=0 current_probe=0 resend=0 can_probe=0 : [3]
Mon May 25 08:01:23 2020 us=186269 ACK reliable_send_timeout 604800 [3]
Mon May 25 08:01:23 2020 us=186280 TLS: tls_process: timeout set to 16
Mon May 25 08:01:23 2020 us=186299 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=186318 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:23 2020 us=186332 tls_multi_process_dowork > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+16s)
Mon May 25 08:01:23 2020 us=186347 process_io > event_timeout_trigger &c->c2.tls_wakeup &c->c2.timeval=1.980382s ->  1.980382s retry=-1
Mon May 25 08:01:23 2020 us=186361 PO_CTL rwflags=0x0001 ev=3 arg=0x080f2c04
Mon May 25 08:01:23 2020 us=186424 I/O WAIT T?|T?|SR|Sw [1.980382s]
Mon May 25 08:01:25 2020 us=166935  event_wait returned 0
Mon May 25 08:01:25 2020 us=167009 I/O WAIT status=0x0020
Mon May 25 08:01:25 2020 us=167030 check_add_routes > event_timeout_trigger &c->c2.route_wakeup &c->c2.timeval=604800.000000s ->  604800.000000s retry=-1
Mon May 25 08:01:25 2020 us=167045 check_server_poll_timeout > event_timeout_trigger &c->c2.server_poll_interval &c->c2.timeval=604800.000000s ->  WANTS WAKEUP in  2.000000s retry=-1 NOW
Mon May 25 08:01:25 2020 us=167057 check_server_poll_timeout_dowork > event_timeout_reset &c->c2.server_poll_interval
Mon May 25 08:01:25 2020 us=167069 check_server_poll_timeout_dowork > event_timeout_clear &c->c2.server_poll_interval
Mon May 25 08:01:25 2020 us=167081 check_pmtud > event_timeout_trigger &c->c2.pmtud_interval &c->c2.timeval=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:25 2020 us=167092 TIMER: coarse timer wakeup 2 seconds
Mon May 25 08:01:25 2020 us=167104 check_tls > event_timeout_trigger &c->c2.tls_wakeup &tmp=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:25 2020 us=167117 check_fragment > event_timeout_trigger &c->c2.fragment_interval &tmp=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:25 2020 us=167131 PO_CTL rwflags=0x0001 ev=3 arg=0x080f2c04
Mon May 25 08:01:25 2020 us=167149 I/O WAIT T?|T?|SR|Sw [2.000000s]
Mon May 25 08:01:27 2020 us=168775  event_wait returned 0
Mon May 25 08:01:27 2020 us=168827 I/O WAIT status=0x0020
Mon May 25 08:01:27 2020 us=168845 check_add_routes > event_timeout_trigger &c->c2.route_wakeup &c->c2.timeval=604800.000000s ->  604800.000000s retry=-1
Mon May 25 08:01:27 2020 us=168858 check_server_poll_timeout > event_timeout_trigger &c->c2.server_poll_interval &c->c2.timeval=604800.000000s ->  604800.000000s retry=-1
Mon May 25 08:01:27 2020 us=168871 check_pmtud > event_timeout_trigger &c->c2.pmtud_interval &c->c2.timeval=604800.000000s ->  WANTS WAKEUP in  4.000000s retry=-1 NOW
Mon May 25 08:01:27 2020 us=168904 PMTUD: Start PMTU Discovery from PMTU=250 max_probe=54
Mon May 25 08:01:27 2020 us=168918 TIMER: coarse timer wakeup 4 seconds
Mon May 25 08:01:27 2020 us=168930 check_tls > event_timeout_trigger &c->c2.tls_wakeup &tmp=4.000000s ->  4.000000s retry=-1
Mon May 25 08:01:27 2020 us=168960 TLS: tls_multi_process: i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:27 2020 us=168974 TLS: tls_process: chg=0 ks=S_SENT_KEY lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:27 2020 us=169019 PMTUD: send probe size=54 -overhead=42
Mon May 25 08:01:27 2020 us=169033 ACK mark active outgoing ID 2 (PMTU probe)
Mon May 25 08:01:27 2020 us=169043 Outgoing Ciphertext -> Reliable
Mon May 25 08:01:27 2020 us=169056 ACK reliable_can_send active=1 current=0 current_probe=1 resend=0 can_probe=0 : [3] p2
Mon May 25 08:01:27 2020 us=169067 ACK reliable_send ID 2 (size=16 to=2)
Mon May 25 08:01:27 2020 us=169079 Reliable -> TCP/UDP
Mon May 25 08:01:27 2020 us=169090 ACK reliable_send_timeout 2 [3] p2
Mon May 25 08:01:27 2020 us=169100 TLS: tls_process: timeout set to 2
Mon May 25 08:01:27 2020 us=169118 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:27 2020 us=169136 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:27 2020 us=169149 check_tls_dowork > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+2s)
Mon May 25 08:01:27 2020 us=169160 check_tls_dowork > event_timeout_trigger &c->c2.tls_wakeup &c->c2.timeval=4.000000s ->  WANTS WAKEUP in  2.000000s retry=-1
Mon May 25 08:01:27 2020 us=169194 check_fragment > event_timeout_trigger &c->c2.fragment_interval &tmp=2.000000s ->  2.000000s retry=-1
Mon May 25 08:01:27 2020 us=169225 UDPv4 WRITE [26] to [AF_INET]192.168.254.98:1194: P_CONTROL_V1 kid=0 sid=9ed8360c d8c6d91d [ ] pid=2 DATA 0d4567a8 37f90c7c 01b0be25
Mon May 25 08:01:27 2020 us=169345 UDPv4 pmtu-probe returned 26
Mon May 25 08:01:27 2020 us=169381 TLS: tls_multi_process: i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:27 2020 us=169393 TLS: tls_process: chg=0 ks=S_SENT_KEY lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:27 2020 us=169419 ACK reliable_can_send active=1 current=0 current_probe=0 resend=0 can_probe=0 : [3] p2
Mon May 25 08:01:27 2020 us=169432 ACK reliable_send_timeout 2 [3] p2
Mon May 25 08:01:27 2020 us=169442 TLS: tls_process: timeout set to 2
Mon May 25 08:01:27 2020 us=169501 TLS: tls_multi_process: i=1 state=S_INITIAL, mysid=56f52287 28dc5db1, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:27 2020 us=169527 TLS: tls_multi_process: i=2 state=S_UNDEF, mysid=00000000 00000000, stored-sid=00000000 00000000, stored-ip=[undef]
Mon May 25 08:01:27 2020 us=169540 process_outgoing_link > event_timeout_init &c->c2.tls_wakeup at now+wakeup (+2s)
Mon May 25 08:01:27 2020 us=169554 PO_CTL rwflags=0x0001 ev=3 arg=0x080f2c04
Mon May 25 08:01:27 2020 us=169630 I/O WAIT T?|T?|SR|Sw [2.000000s]
Mon May 25 08:01:27 2020 us=169749 PO_WAIT[0,0] fd=3 rev=0x00000001 rwflags=0x0001 arg=0x080f2c04
Mon May 25 08:01:27 2020 us=169774  event_wait returned 1
Mon May 25 08:01:27 2020 us=169785 I/O WAIT status=0x0001
Mon May 25 08:01:27 2020 us=169802 UDPv4 read returned 22
Mon May 25 08:01:27 2020 us=169828 UDPv4 READ [22] from [AF_INET]192.168.254.98:1194: P_ACK_V1 kid=0 sid=44c533ff 05d950ca [ 2 sid=9ed8360c d8c6d91d ]
Mon May 25 08:01:27 2020 us=169872 TLS: control channel, op=P_ACK_V1, IP=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:27 2020 us=169900 TLS: initial packet test, i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, rec-sid=44c533ff 05d950ca, rec-ip=[AF_INET]192.168.254.98:1194, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:27 2020 us=169914 TLS: found match, session[0], sid=44c533ff 05d950ca
Mon May 25 08:01:27 2020 us=169927 TLS: received control channel packet s#=0 sid=44c533ff 05d950ca
Mon May 25 08:01:27 2020 us=169960 PMTUD: Probe acked. Update PMTU=54 Next probe=54 DONE
Mon May 25 08:01:27 2020 us=169985 Updated PMTU: [ TLS-AUTH:0 LHR:0 PMTU:54 P:28 CHR:4 COH:32 CA:8 C:0 F:0 PI:0 ]
Mon May 25 08:01:27 2020 us=170020 ACK received for pid p2, deleting from send buffer
Mon May 25 08:01:27 2020 us=170047 TLS: tls_multi_process: i=0 state=S_SENT_KEY, mysid=9ed8360c d8c6d91d, stored-sid=44c533ff 05d950ca, stored-ip=[AF_INET]192.168.254.98:1194
Mon May 25 08:01:27 2020 us=170059 TLS: tls_process: chg=0 ks=S_SENT_KEY lame=S_UNDEF to_link->len=0 wakeup=604800
Mon May 25 08:01:27 2020 us=170100 Assertion failed at /home/radu/proj/ovpn/src/openvpn/reliable.c:601 (success)
Mon May 25 08:01:27 2020 us=170538 Exiting due to fatal error
Aborted

#endif
    }
  return ret;
}

/* get active buffer for next sequentially increasing key ID */
struct buffer *
reliable_get_buf_sequenced (struct rec_reliable *rel)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct rec_reliable_entry *e = &rel->array[i];
      if (e->active && e->packet_id == rel->packet_id)
	{
	  return &e->buf;
	}
    }
  return NULL;
}

void reliable_renumber (struct send_reliable *rel, int offset)
{
  int i;
  packet_id_type net_pid;

  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      if (e->active >= REL_ACTIVE)
	{
          e->packet_id += offset;
          e->next_try = now;
          
	  net_pid = htonpid (e->packet_id);
          buf_advance(&e->buf, sizeof (net_pid));
          buf_write_prepend (&e->buf, &net_pid, sizeof (net_pid));
	}
    }
  rel->packet_id += offset;
}

/* return true if reliable_send would return a non-NULL result */
reliable_can_t
reliable_can_send (struct send_reliable *rel, struct frame *frame)
{
  struct gc_arena gc = gc_new ();
  int i;
#if defined(ENABLE_DEBUG)
  int n_active = 0;
#endif
  int n_resend = 0;
  int n_current = 0;
  int n_current_probe = 0;
  bool can_probe = false;

  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      if (e->active == REL_ACTIVE)
	{
#if defined(ENABLE_DEBUG)
	  ++n_active;
#endif
          if (e->next_try == 0)
	    ++n_current;
	  else if (now >= e->next_try)
            ++n_resend;
	}
      else if (e->active == REL_PMTUD_PROBE)
        {
          if (e->next_try != 0 && now >= e->next_try)
            {
                if (!plpmtud_lostprobe(&rel->pmtud_state, e->buf.len +
                        frame_get_link_encapsulation(frame), false))
                  {
                    /* Discovery not done, can send another probe right away */
                    can_probe = true;
                  }
                else
                  reliable_update_mtu(rel, frame, plpmtud_get_pmtu(&rel->pmtud_state));
                buf_init (&e->buf, rel->offset);
                e->active = REL_ACKED;
            }
          else
            {
#if defined(ENABLE_DEBUG)
              ++n_active;
#endif
              if (e->next_try == 0)
                ++n_current_probe;
            }
        }

      if (e->active == REL_ACKED && can_probe)
        {
          break;
        }
    }
  dmsg (D_REL_DEBUG, "ACK reliable_can_send active=%d current=%d current_probe=%d resend=%d can_probe=%d : %s",
       n_active,
       n_current,
       n_current_probe,
       n_resend,
       can_probe,
       reliable_print_send_ids (rel, &gc));

  gc_free (&gc);
    /* If a probe is not in queue now, but PMTUD wants and can send one,
     * tell the caller to not send anything else before this probe.
     */
  return can_probe ? RELIABLE_CAN_PROBE :
      (n_current_probe == 0 && n_resend > 0) ? RELIABLE_CAN_RESEND :
      (n_current_probe > 0 || n_current > 0) ? RELIABLE_CAN_SEND : RELIABLE_CAN_NOT_SEND;
}

#ifdef EXPONENTIAL_BACKOFF
/* return a unique point-in-time to trigger retry */
static time_t
reliable_unique_retry (struct send_reliable *rel, time_t retry)
{
  int i;
  while (true)
    {
      for (i = 0; i < SIZE(rel->array); ++i)
	{
	  struct send_reliable_entry *e = &rel->array[i];
	  if (e->active >= REL_ACTIVE && e->next_try == retry)
	    goto again;
	}
      break;
    again:
      ++retry;
    }
  return retry;
}
#endif

/* return next buffer to send to remote */
struct buffer *
reliable_send (struct send_reliable *rel, int *opcode)
{
  int i;
  struct send_reliable_entry *best = NULL;
  const time_t local_now = now;

  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      if (e->active >= REL_ACTIVE && local_now >= e->next_try)
	{
	  if (!best || reliable_pid_lt (e->packet_id, best->packet_id))
	    best = e;
	}
    }
  if (best)
    {
#ifdef EXPONENTIAL_BACKOFF
      /* exponential backoff */
      best->next_try = reliable_unique_retry (rel, local_now + best->timeout);
      best->timeout *= 2;
#else
      /* constant timeout, no backoff */
      best->next_try = local_now + best->timeout;
#endif
      *opcode = best->opcode;
      dmsg (D_REL_DEBUG, "ACK reliable_send ID " packet_id_format " (size=%d to=%d)",
	   (packet_id_print_type)best->packet_id, best->buf.len,
	   (int)(best->next_try - local_now));
      return &best->buf;
    }
  return NULL;
}

/* in how many seconds should we wake up to check for timeout */
/* if we return BIG_TIMEOUT, nothing to wait for */
interval_t
reliable_send_timeout (const struct send_reliable *rel)
{
  struct gc_arena gc = gc_new ();
  interval_t ret = BIG_TIMEOUT;
  int i;
  const time_t local_now = now;

  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct send_reliable_entry *e = &rel->array[i];

      if (e->active >= REL_ACTIVE && e->next_try)
	{
	  if (e->next_try <= local_now)
	    {
	      ret = 0;
	      break;
	    }
	  else
	    {
	      ret = min_int (ret, e->next_try - local_now);
	    }
	}
    }

  dmsg (D_REL_DEBUG, "ACK reliable_send_timeout %d %s",
       (int) ret,
       reliable_print_send_ids (rel, &gc));

  gc_free (&gc);
  return ret;
}

/*
 * Enable an incoming buffer previously returned by a get function as active.
 */

void
reliable_mark_active_incoming (struct rec_reliable *rel, struct buffer *buf,
			       packet_id_type pid)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct rec_reliable_entry *e = &rel->array[i];
      if (buf == &e->buf)
	{
	  e->active = true;

	  /* packets may not arrive in sequential order */
	  e->packet_id = pid;

	  /* check for replay */
	  ASSERT (!reliable_pid_lt (pid, rel->packet_id));

	  dmsg (D_REL_DEBUG, "ACK mark active incoming ID " packet_id_format, (packet_id_print_type)e->packet_id);
	  return;
	}
    }
  ASSERT (0);			/* buf not found in rel */
}

/*
 * Enable an outgoing buffer previously returned by a get function as active.
 */

bool
reliable_mark_active_outgoing (struct send_reliable *rel, struct buffer *buf, int opcode, int activation, int overhead)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct send_reliable_entry *e = &rel->array[i];
      if (buf == &e->buf)
	{
          if (activation == REL_PMTUD_PROBE)
            {
              /* Look for a previously acked packet, and reuse it.
               * When probes get lost, there is no uncertainty about what
               * packet_id the peer expects next.
               */
              ASSERT (overhead != 0);
              if ( e->active == REL_ACKED && 
                  plpmtud_send_opportunity(&rel->pmtud_state, buf, overhead) )
                {
                  e->active = REL_PMTUD_PROBE;
                }
              else
                {
                    /* If this buffer was not previously acked, send it to be
                     * acked, so it can be used as probe in the future.
                     */
                    return false;
                }
            }
          else
            {
              /* Write mode, increment packet_id (i.e. sequence number)
                linearly and prepend id to packet */
              e->packet_id = rel->packet_id++;
              e->active = REL_ACTIVE;
            }
          packet_id_type net_pid;
          net_pid = htonpid (e->packet_id);
          ASSERT (buf_write_prepend (buf, &net_pid, sizeof (net_pid)));
          e->timeout = rel->initial_timeout;
          e->opcode = opcode;
	  e->next_try = 0;
      e->sent_time = timeref;
	  dmsg (D_REL_DEBUG, "ACK mark active outgoing ID " packet_id_format "%s",
           (packet_id_print_type)e->packet_id,
            e->active == REL_PMTUD_PROBE ? " (PMTU probe)" : "");
	  return true;
	}
    }
  ASSERT (0);			/* buf not found in rel */
  return false;
}

/* delete a buffer previously activated by reliable_mark_active() */
void
reliable_mark_deleted (struct rec_reliable *rel, struct buffer *buf, bool inc_pid)
{
  int i;
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      struct rec_reliable_entry *e = &rel->array[i];
      if (buf == &e->buf)
	{
	  e->active = false;
	  if (inc_pid)
	    rel->packet_id = e->packet_id + 1;
	  return;
	}
    }
  ASSERT (0);
}

#if 0

void
reliable_ack_debug_print (const struct reliable_ack *ack, char *desc)
{
  int i;

  printf ("********* struct reliable_ack %s\n", desc);
  for (i = 0; i < ack->len; ++i)
    {
      printf ("  %d: " packet_id_format "\n", i, (packet_id_print_type) ack->packet_id[i]);
    }
}

void
reliable_debug_print (const struct send_reliable *rel, char *desc)
{
  int i;

  printf ("********* struct reliable %s\n", desc);
  printf ("  initial_timeout=%d\n", (int)rel->initial_timeout);
  printf ("  packet_id=" packet_id_format "\n", rel->packet_id);
  printf ("  now=" time_format "\n", now);
  for (i = 0; i < SIZE(rel->array); ++i)
    {
      const struct send_reliable_entry *e = &rel->array[i];
      if (e->active)
	{
	  printf ("  %d: packet_id=" packet_id_format " len=%d", i, e->packet_id, e->buf.len);
	  printf (" next_try=" time_format, e->next_try);
	  printf ("\n");
	}
    }
}

#endif

#else
static void dummy(void) {}
#endif /* ENABLE_SSL*/
