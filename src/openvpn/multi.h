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

/**
 * @file Header file for server-mode related structures and functions.
 */

#ifndef MULTI_H
#define MULTI_H

#if P2MP_SERVER

#include "init.h"
#include "forward.h"
#include "mroute.h"
#include "mbuf.h"
#include "list.h"
#include "schedule.h"
#include "pool.h"
#include "mudp.h"
#include "mtcp.h"
#include "perf.h"
#include "netlink.h"
#include "balancer.h"

/*
 * Walk (don't run) through the routing table,
 * deleting old entries, and possibly multi_instance
 * structs as well which have been marked for deletion.
 */
struct multi_reap
{
  int bucket_base;
  int buckets_per_pass;
  time_t last_call;
};

/* A queue of instances is used to keep track of which have packets to send
 */
/*
 * struct multi_instance;
struct multi_instance_queue_item {
    LIST_ENTRY(multi_instance_queue_item) instances;
    struct multi_instance *ptr;
};
*/

/**
 * Server-mode state structure for one single VPN tunnel.
 *
 * This structure is used by OpenVPN processes running in server-mode to
 * store state information related to one single VPN tunnel.
 *
 * The @ref tunnel_state "Structure of VPN tunnel state storage" related
 * page describes the role the structure plays when OpenVPN is running in
 * server-mode.
 */
struct multi_instance {
  struct schedule_entry se;    /* this must be the first element of the structure */
  struct gc_arena gc;
  bool defined;
  bool halt;
  int refcount;
  int route_count;             /* number of routes (including cached routes) owned by this instance */
  time_t created;               /**< Time at which a VPN tunnel instance
                                 *   was created.  This parameter is set
                                 *   by the \c multi_create_instance()
                                 *   function. */
  struct mroute_addr real;      /**< External network address of the
                                 *   remote peer. */
  ifconfig_pool_handle vaddr_handle;
  const char *msg_prefix;

  /* queued outgoing data in Server/TCP mode */
  LIST_ENTRY(multi_instance) pending_queue;
  unsigned int tcp_rwflags;
  struct mbuf_set *tcp_link_out_deferred;
  bool socket_set_called;

  in_addr_t reporting_addr;       /* IP address shown in status listing */

  bool did_open_context;
  bool did_real_hash;
  bool did_iter;
#ifdef MANAGEMENT_DEF_AUTH
  bool did_cid_hash;
  struct buffer_list *cc_config;
#endif
  bool did_iroutes;
  int n_clients_delta; /* added to multi_context.n_clients when instance is closed */

  struct context context;       /**< The context structure storing state
                                 *   for this VPN tunnel. */
};


/**
 * Main OpenVPN server state structure.
 *
 * This structure is used by OpenVPN processes running in server-mode to
 * store all the VPN tunnel and process-wide state.
 *
 * The @ref tunnel_state "Structure of VPN tunnel state storage" related
 * page describes the role the structure plays when OpenVPN is running in
 * server-mode.
 */
struct multi_context {
# define MC_UNDEF                      0
# define MC_SINGLE_THREADED            (1<<0)
# define MC_MULTI_THREADED_MASTER      (1<<1)
# define MC_MULTI_THREADED_WORKER      (1<<2)
# define MC_MULTI_THREADED_SCHEDULER   (1<<3)
# define MC_WORK_THREAD                (MC_MULTI_THREADED_WORKER|MC_MULTI_THREADED_SCHEDULER)
  int thread_mode;

  struct hash *hash;            /**< VPN tunnel instances indexed by real
                                 *   address of the remote peer. */
  struct hash *vhash;           /**< VPN tunnel instances indexed by
                                 *   virtual address of remote hosts. */
  struct hash *iter;            /**< VPN tunnel instances indexed by real
                                 *   address of the remote peer, optimized
                                 *   for iteration. */
  struct schedule *schedule;
  struct mbuf_set *mbuf;        /**< Set of buffers for passing data
                                 *   channel packets between VPN tunnel
                                 *   instances. */
  struct multi_tcp *mtcp;       /**< State specific to OpenVPN using TCP
                                 *   as external transport. */
  struct ifconfig_pool *ifconfig_pool;
  struct frequency_limit *new_connection_limiter;
  struct mroute_helper *route_helper;
#if defined(BALANCER_REAPING)
  struct multi_reap *reaper;
#endif
  struct mroute_addr local;
  bool enable_c2c;
  int max_clients;
  int tcp_queue_limit;
  int status_file_version;
  int n_clients; /* current number of authenticated clients */

#ifdef MANAGEMENT_DEF_AUTH
  struct hash *cid_hash;
  unsigned long cid_counter;
#endif

  LIST_HEAD(multi_instance_queue, multi_instance) pending_tun, pending_link;
  struct multi_instance *earliest_wakeup;
  struct multi_instance **mpp_touched;
  time_t per_second_trigger;

  struct context top;           /**< Storage structure for process-wide
                                 *   configuration. */

  /*
   * Timer object for stale route check
   */
  struct event_timeout stale_routes_check_et;
};

/*
 * Host route
 */
struct multi_route
{
  struct mroute_addr addr;
  struct multi_balancer balancer;

#ifdef IMPLEMENT_ROUTE_CACHING
# define MULTI_ROUTE_CACHE   (1<<0)
# define MULTI_ROUTE_AGEABLE (1<<1)
# define MULTI_ROUTE_DELETED (1<<2)

  unsigned int cache_generation;
#endif
# define MULTI_ROUTE_STATIC  (1<<3)
  unsigned int flags;
  time_t last_reference;
  unsigned int refcount;
};


/**************************************************************************/
/**
 * Main event loop for OpenVPN in server mode.
 * @ingroup eventloop
 *
 * This function calls the appropriate main event loop function depending
 * on the transport protocol used:
 *  - \c tunnel_server_udp()
 *  - \c tunnel_server_tcp()
 *
 * @param top          - Top-level context structure.
 */
void tunnel_server (struct context *top);


const char *multi_instance_string (const struct multi_instance *mi, bool null, struct gc_arena *gc);

/*
 * Called by mtcp.c, mudp.c, or other (to be written) protocol drivers
 */

void multi_init (struct multi_context *m, struct context *t, bool tcp_mode, int thread_mode);
void multi_uninit (struct multi_context *m);

void multi_top_init (struct multi_context *m, const struct context *top);
void multi_top_free (struct multi_context *m);

struct multi_instance *multi_create_instance (struct multi_context *m, const struct mroute_addr *real);
void multi_close_instance (struct multi_context *m, struct multi_instance *mi, bool shutdown);
void multi_close_instance_free (struct multi_context *m, struct multi_instance *mi);

bool multi_process_timeout (struct multi_context *m, const unsigned int mpp_flags);

#define MPP_PRE_SELECT             (1<<0)
#define MPP_CONDITIONAL_PRE_SELECT (1<<1)
#define MPP_CLOSE_ON_SIGNAL        (1<<2)
#define MPP_RECORD_TOUCH           (1<<3)


/**************************************************************************/
/**
 * Perform postprocessing of a VPN tunnel instance.
 *
 * After some VPN tunnel activity has taken place, the VPN tunnel's state
 * may need updating and some follow-up action may be required.  This
 * function controls the necessary postprocessing.  It is called by many
 * other functions that handle VPN tunnel related activity, such as \c
 * multi_process_incoming_link(), \c multi_process_outgoing_link(), \c
 * multi_process_incoming_tun(), \c multi_process_outgoing_tun(), and \c
 * multi_process_timeout(), among others.
 *
 * @param m            - The single \c multi_context structure.
 * @param mi           - The \c multi_instance of the VPN tunnel to be
 *                       postprocessed.
 * @param flags        - Fast I/O optimization flags.
 *
 * @return
 *  - True, if the VPN tunnel instance \a mi was not closed due to a
 *    signal during processing.
 *  - False, if the VPN tunnel instance \a mi was closed.
 */
bool multi_process_post (struct multi_context *m, struct multi_instance *mi, const unsigned int flags);


/**************************************************************************/
/**
 * Demultiplex and process a packet received over the external network
 * interface.
 * @ingroup external_multiplexer
 *
 * This function determines which VPN tunnel instance the incoming packet
 * is associated with, and then calls \c process_incoming_link() to handle
 * it.  Afterwards, if the packet is destined for a broadcast/multicast
 * address or a remote host reachable through a different VPN tunnel, this
 * function takes care of sending it they are.
 *
 * @note This function is only used by OpenVPN processes which are running
 *     in server mode, and can therefore sustain multiple active VPN
 *     tunnels.
 *
 * @param m            - The single \c multi_context structure.
 * @param instance     - The VPN tunnel state structure associated with
 *                       the incoming packet, if known, as is the case
 *                       when using TCP transport. Otherwise NULL, as is
 *                       the case when using UDP transport.
 * @param mpp_flags    - Fast I/O optimization flags.
 */
bool multi_process_incoming_link (struct multi_context *m, struct multi_instance *instance, const unsigned int mpp_flags);


/**
 * Determine the destination VPN tunnel of a packet received over the
 * virtual tun/tap network interface and then process it accordingly.
 * @ingroup internal_multiplexer
 *
 * This function determines which VPN tunnel instance the packet is
 * destined for, and then calls \c process_outgoing_tun() to handle it.
 *
 * @note This function is only used by OpenVPN processes which are running
 *     in server mode, and can therefore sustain multiple active VPN
 *     tunnels.
 *
 * @param m            - The single \c multi_context structure.
 * @param mpp_flags    - Fast I/O optimization flags.
 */
bool multi_process_incoming_tun (struct multi_context *m, const unsigned int mpp_flags);


void multi_process_drop_outgoing_tun (struct multi_context *m, const unsigned int mpp_flags);

void multi_print_status (struct multi_context *m, struct status_output *so, const int version);

struct multi_route * multi_get_route (struct multi_context *m,
		  const struct mroute_addr *addr,
		  const unsigned int flags);

struct multi_instance * multi_learn_addr (struct multi_context *m,
		  struct multi_instance *mi,
		  const struct mroute_addr *addr,
		  const unsigned int flags);

bool multi_unlearn_addr (struct multi_context *m,
                         struct multi_instance *mi,
                         const struct mroute_addr *addr);
struct multi_instance *multi_get_queue (struct mbuf_set *ms);

void multi_add_mbuf (struct multi_context *m,
		     struct multi_instance *mi,
		     struct mbuf_buffer *mb);

void multi_ifconfig_pool_persist (struct multi_context *m, bool force);

bool multi_process_signal (struct multi_context *m, struct context *t);

void multi_close_instance_on_signal (struct multi_context *m, struct multi_instance *mi);

void init_management_callback_multi (struct multi_context *m);
void uninit_management_callback_multi (struct multi_context *m);

void multi_schedule_context_wakeup_if_sooner (struct multi_context *m, struct multi_instance *mi);

void push_get_connection_params (struct multi_context *m, struct multi_instance *mi);

/*
 * Return true if our output queue is not full
 */
static inline bool
multi_output_queue_ready (const struct multi_context *m,
			  const struct multi_instance *mi)
{
  if (mi->tcp_link_out_deferred)
    return mbuf_len (mi->tcp_link_out_deferred) <= m->tcp_queue_limit;
  else
    return true;
}

static inline bool
multi_is_pending (struct multi_instance *mi)
{
    return (mi->pending_queue.le_prev != NULL);
}

/*
 * Calls to multi_set_pending are unusual, they indicate the system's buffers
 * are not well setup for the workload, and that some packets may be dropped
 * within openvpn as a result. These drops won't be counted as "errored packets"
 * by the OS, so the (send) buffers should be adjusted to avoid pending.
 * TODO: This function can be used to automatically increase send buffers and/or
 * txqueuelen to its optimal value for the workload.
 */
#define multi_set_pending(q,mi) do {\
    msg(D_MULTI_LOW, "%s > multi_set_pending %s", __FUNCTION__, #q); \
    multi_set_pending_fn(q,mi); \
} while(0)
static inline void
multi_set_pending_fn (struct multi_instance_queue *queue, struct multi_instance *mi)
{
#if defined(TEST_HARNESS)
  /* In the test harness, link writes cannot block, so there is no reason
   * to queue writes.
   */
//  ASSERT(mi == NULL && "Writes in the test harness never block");
#endif
  ASSERT(mi != NULL && "Only add to queue, removal is automatic on get");
  /* FIXME: Need a way to mark items so they don't get enqueued twice
   * ie, use (elm)->field.le_prev = NULL to mark unused item.
   * set_pending should return a boolean to indicate failed add (ie, drop the
   * packet instead of enqueueing) intead of the ASSERT
   */
  ASSERT(mi->pending_queue.le_prev == NULL && "Already pending");
  LIST_INSERT_HEAD(queue, mi, pending_queue);
}
/* Get the next pending multi_instance, and remove it from the pending_queue
 */
    
static inline struct multi_instance *
multi_get_pending (struct multi_instance_queue *queue)
{
  struct multi_instance *mi = LIST_FIRST(queue);
  
  if (mi)
    {
      LIST_REMOVE(mi, pending_queue);
      LIST_FIRST(queue) = LIST_NEXT(mi, pending_queue);
      mi->pending_queue.le_prev = NULL;
    }
  return mi;
}

/* Remove a multi_instance from a pending queue
 */
static inline void
multi_remove_pending (struct multi_instance_queue *queue, struct multi_instance *mi)
{
    struct multi_instance *i;
    LIST_FOREACH(i, queue, pending_queue)
    {
      if (i == mi)
        {
          if (LIST_FIRST(queue) == i)
            LIST_FIRST(queue) = LIST_NEXT(i, pending_queue);
          LIST_REMOVE(i, pending_queue);
          break;
        }
    }
}

/*
 * Determine which instance has pending output
 * and prepare the output for sending in
 * the to_link buffer.
 */
static inline struct multi_instance *
multi_process_outgoing_link_pre (struct multi_context *m)
{
  return multi_get_pending(&m->pending_link);
}

/*
 * Per-client route quota management
 */

void route_quota_exceeded (const struct multi_context *m, const struct multi_instance *mi);

static inline void
route_quota_inc (struct multi_instance *mi)
{
  ++mi->route_count;
}

static inline void
route_quota_dec (struct multi_instance *mi)
{
  ASSERT(mi->route_count > 0);
  --mi->route_count;
}

/* can we add a new route? */
static inline bool
route_quota_test (const struct multi_context *m, const struct multi_instance *mi)
{
  if (mi->route_count >= mi->context.options.max_routes_per_client)
    {
      route_quota_exceeded (m, mi);
      return false;
    }
  else
    return true;
}

/*
 * Instance reference counting
 */

static inline void
multi_instance_inc_refcount (struct multi_instance *mi)
{
  ++mi->refcount;
}

static inline void
multi_instance_dec_refcount (struct multi_context *m, struct multi_instance *mi)
{
  mi->refcount--;
  ASSERT(mi->refcount >= 0);
  if (mi->refcount <= 0)
    {
      ASSERT(mi->route_count == 0);
      multi_close_instance_free(m, mi);
      gc_free (&mi->gc);
      free (mi);
    }
}

static inline void
multi_route_del (struct multi_route *route)
{
  free (route);
}

#ifdef IMPLEMENT_ROUTE_CACHING
static inline bool
multi_route_defined (const struct multi_context *m,
		     const struct multi_route *r)
{
  if (r->instance->halt)
    return false;
  else if ((r->flags & MULTI_ROUTE_CACHE)
	   && r->cache_generation != m->route_helper->cache_generation)
    return false;
  else if ((r->flags & MULTI_ROUTE_AGEABLE)
	   && r->last_reference + m->route_helper->ageable_ttl_secs < now)
    return false;
  else if (r->flags & MULTI_ROUTE_DELETED)
    return false;
  else
    return true;
}
#endif

/*
 * Set a msg() function prefix with our current client instance ID.
 */

static inline void
set_prefix (struct multi_instance *mi)
{
#ifdef MULTI_DEBUG_EVENT_LOOP
  if (mi->msg_prefix)
    printf ("[%s]\n", mi->msg_prefix);
#endif
  msg_set_prefix (mi->msg_prefix);
}

static inline void
clear_prefix (void)
{
#ifdef MULTI_DEBUG_EVENT_LOOP
  printf ("[NULL]\n");
#endif
  msg_set_prefix (NULL);
}

#if defined(BALANCER_REAPING)
/*
 * Instance Reaper
 *
 * Reaper constants.  The reaper is the process where the virtual address
 * and virtual route hash table is scanned for dead entries which are
 * then removed.  The hash table could potentially be quite large, so we
 * don't want to reap in a single pass.
 */

#define REAP_MAX_WAKEUP   10  /* Do reap pass at least once per n seconds */
#define REAP_DIVISOR     256  /* How many passes to cover whole hash table */
#define REAP_MIN          16  /* Minimum number of buckets per pass */
#define REAP_MAX        1024  /* Maximum number of buckets per pass */
#endif

/*
 * Mark a cached host route for deletion after this
 * many seconds without any references.
 */
#define MULTI_CACHE_ROUTE_TTL 60

#if defined(BALANCER_REAPING)
static inline void
multi_reap_process (struct multi_context *m)
{
  void multi_reap_process_dowork (struct multi_context *m);
  if (m->reaper->last_call != now)
    multi_reap_process_dowork (m);
}
#endif

static inline void
multi_process_per_second_timers (struct multi_context *m)
{
  if (m->per_second_trigger != now)
    {
      void multi_process_per_second_timers_dowork (struct multi_context *m);
      multi_process_per_second_timers_dowork (m);
      m->per_second_trigger = now;
    }
}

/*
 * Compute earliest timeout expiry from the set of
 * all instances.  Output:
 *
 * m->earliest_wakeup : instance needing the earliest service.
 * dest               : earliest timeout as a delta in relation
 *                      to current time.
 */
static inline void
multi_get_timeout (struct multi_context *m, struct timeval *dest)
{
  struct timeval tv;

  CLEAR (tv);
  m->earliest_wakeup = (struct multi_instance *) schedule_get_earliest_wakeup (m->schedule, &tv);
  if (m->earliest_wakeup)
    {
      tv_delta (dest, &timeref, &tv);
#if defined(BALANCER_REAPING)
      if (dest->tv_sec >= REAP_MAX_WAKEUP)
	{
	  m->earliest_wakeup = NULL;
	  dest->tv_sec = REAP_MAX_WAKEUP;
	  dest->tv_usec = 0;
	}
#endif
    }
  else
    {
      dest->tv_sec = BIG_TIMEOUT;
      dest->tv_usec = 0;
    }
}


/**
 * Send a packet over the virtual tun/tap network interface to its locally
 * reachable destination.
 * @ingroup internal_multiplexer
 *
 * This function calls \c process_outgoing_tun() to perform the actual
 * sending of the packet.  Afterwards, it calls \c multi_process_post() to
 * perform server-mode postprocessing.
 *
 * @param m            - The single \c multi_context structure.
 * @param mpp_flags    - Fast I/O optimization flags.
 *
 * @return
 *  - True, if the \c multi_instance associated with the packet sent was
 *    not closed due to a signal during processing.
 *  - Falls, if the \c multi_instance was closed.
 */
/* TODO: remove mpp_flags argument and make it return void */
static inline bool
multi_process_outgoing_tun (struct multi_context *m, const unsigned int mpp_flags)
{
  struct multi_instance *mi;
  bool ret = true;
 
  ASSERT(!LIST_EMPTY(&m->pending_tun));
  while ((mi = multi_get_pending(&m->pending_tun)) != NULL)
  {
    set_prefix (mi);
    ret = process_outgoing_tun (&mi->context);
    if (!ret)
      {
        /* If fail to complete all the sending, add it back to the queue */
        multi_set_pending(&m->pending_tun, mi);
        break;
      }
  }
  clear_prefix ();
  return ret;
}
 

/* TODO: remove mpp_flags argument and make it return void */
static inline bool
multi_process_outgoing_link (struct multi_context *m, const unsigned int mpp_flags)
{
  struct multi_instance *mi;
  bool ret = true;

  while ((mi = multi_get_pending(&m->pending_link)) != NULL || (mi = multi_get_queue (m->mbuf)) != NULL)
  {
    assert(mi->context.c2.buf.len);
    set_prefix (mi);
    assert(mi->context.c2.to_link.len);
    ret = process_outgoing_link (&mi->context);
    if (!ret)
      {
        /* If fail to complete all the sending, add it back to the queue */
        multi_set_pending(&m->pending_link, mi);
        break;
      }
    else
      ret = multi_process_post (m, mi, mpp_flags);
  }
  clear_prefix ();
  return ret;
}

/*
 * Check for signals.
 */
#define MULTI_CHECK_SIG(m,t) EVENT_LOOP_CHECK_SIGNAL (&(m)->top, multi_process_signal, (m), (t))

static inline void
multi_release_io_lock (struct multi_context *m)
{
}

/* Add a single ipV4 iroute.
 * Used to add NETLINK-learnt routes after the connection is initially setup.
 */
void
multi_add_iroute (struct multi_context *m,
		   struct multi_instance *mi,
		   const struct iroute *ir);

/* Add a single ipV6 iroute.
 * Used to add NETLINK-learnt routes after the connection is initially setup.
 */
void
multi_add_iroute6 (struct multi_context *m,
		   struct multi_instance *mi,
		   const struct iroute_ipv6 *ir6);


#if defined(BALANCER_REAPING)

/* Select a peer out of several in the balancer to send traffic to
 * this should be inline in the header
 * Only returns still-connected intances
 */
static inline struct multi_instance *
balancer_select(struct multi_balancer *mb)
{
    struct balancer_instance *i;

  LIST_FOREACH(i, mb, instances)
    {
      if (!i->ptr->halt)
        return i->ptr;
    }

   return NULL;
}
#endif

bool
multi_unlearn_route (struct multi_context *m,
		  const struct mroute_addr *addr);

#endif /* P2MP_SERVER */
#endif /* MULTI_H */
