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

/*
 * The interval_ routines are designed to optimize the calling of a routine
 * (normally tls_multi_process()) which can be called less frequently
 * between triggers.
 */

#ifndef INTERVAL_H
#define INTERVAL_H

#include "otime.h"

/*
 * Measure when n seconds beyond an event have elapsed
 */

struct event_timeout
{
  bool defined;
  interval_t n;
  time_t last; /* time of last event */
};

static inline bool
event_timeout_defined (const struct event_timeout* et)
{
  return et->defined;
}

#if defined(DEBUG_INTERVALS)
#define event_timeout_clear(et) do {\
    dmsg(D_INTERVAL, "%s > event_timeout_clear %s", __FUNCTION__, #et); \
    event_timeout_clear_fn(et); \
} while(0)
static inline void
event_timeout_clear_fn (struct event_timeout* et)
#else
static inline void
event_timeout_clear (struct event_timeout* et)
#endif
{
  et->defined = false;
  et->n = 0;
  et->last = 0;
}

static inline struct event_timeout
event_timeout_clear_ret ()
{
  struct event_timeout ret;
  event_timeout_clear (&ret);
  return ret;
}

#if defined(DEBUG_INTERVALS)
#define event_timeout_init(et, n, now) do {\
    dmsg(D_INTERVAL, "%s > event_timeout_init %s at %s+%s (+%ds)", __FUNCTION__, #et, #now, #n, n); \
    event_timeout_init_fn(et, n, now); \
} while(0)
static inline void
event_timeout_init_fn (struct event_timeout* et, interval_t n, const time_t local_now)
#else
static inline void
event_timeout_init (struct event_timeout* et, interval_t n, const time_t local_now)
#endif
{
  et->defined = true;
  et->n = (n >= 0) ? n : 0;
  et->last = local_now;
}

#if defined(DEBUG_INTERVALS)
#define event_timeout_reset(et) do {\
    dmsg(D_INTERVAL, "%s > event_timeout_reset %s", __FUNCTION__, #et); \
    event_timeout_reset_fn(et); \
} while(0)
static inline void
event_timeout_reset_fn (struct event_timeout* et)
#else
static inline void
event_timeout_reset (struct event_timeout* et)
#endif
{
  if (et->defined)
    et->last = now;
}

static inline void
event_timeout_modify_wakeup (struct event_timeout* et, interval_t n)
{
  /* note that you might need to call reset_coarse_timers after this */
  if (et->defined)
    et->n = (n >= 0) ? n : 0;
}

/*
 * This is the principal function for testing and triggering recurring
 * timers and will return true on a timer signal event.
 * If et_const_retry == ETT_DEFAULT and a signal occurs,
 * the function will return true and *et will be armed for the
 * next event.  If et_const_retry >= 0 and a signal occurs,
 * *et will not be touched, but *tv will be set to
 * minimum (*tv, et_const_retry) for a future re-test,
 * and the function will return true.
 */

#define ETT_DEFAULT (-1)

#if defined(DEBUG_INTERVALS)
#define event_timeout_trigger(et, tv, retry) \
     dmsg_event_timeout_trigger(__FUNCTION__, #et, et, #tv, tv, retry)

bool event_timeout_trigger_fn (struct event_timeout *et,
			    struct timeval *tv,
			    const int et_const_retry);

inline static bool
dmsg_event_timeout_trigger(const char*f, const char*ets, struct event_timeout *et, const char*tvs, struct timeval *tv, const int retry)
{
  struct timeval oldtv = *tv;
  bool trig = event_timeout_trigger_fn(et, tv, retry);

  dmsg(D_INTERVAL, "%s > event_timeout_trigger %s %s=%ld.%06lds -> %s %ld.%06lds retry=%d%s", 
        f, ets, tvs, 
         oldtv.tv_sec, oldtv.tv_usec, 
         oldtv.tv_sec != tv->tv_sec ? " WANTS WAKEUP in " : "",
         tv->tv_sec, tv->tv_usec, 
         retry,
         trig ? " NOW" : ""
         );
  return trig;
}
#else
bool event_timeout_trigger (struct event_timeout *et,
			    struct timeval *tv,
			    const int et_const_retry);
#endif


#endif /* INTERVAL_H */
