#ifndef NETLINK_H
#define NETLINK_H

#include "syshead.h"
#include "error.h"
#include <linux/netlink.h>

struct multi_context;
struct multi_instance;
struct context;
#define NETLINK_SHIFT       (10)
#define NETLINK_READ        (1<<NETLINK_SHIFT)
#define NETLINK_WRITE       (1<<(NETLINK_SHIFT+1))

struct netlink_socket
{
  socket_descriptor_t sd;
  struct sockaddr_nl addr;

};

extern struct netlink_socket *netlink;

#define D_NETLINK_ERRORS       LOGLEV(1, 14, M_NONFATAL)   /* Errors that likely affect functionality */
#define D_NETLINK_DEBUG        LOGLEV(4, 70, M_DEBUG|M_NOIPREFIX)  /* show medium-freq multi debugging info */
#define D_NETLINK_MEDIUM       LOGLEV(4, 58, 0)        /* show medium frequency netlink messages */

static inline unsigned int
netlink_set (struct netlink_socket *tt,
         struct event_set *es,
         void *arg)
{
  if (tt->sd>=0) event_ctl (es, tt->sd, EVENT_READ, arg);
}
void init_netlink (struct context *c);
void open_netlink (struct context *c);
void close_netlink ();
void free_netlink ();
void multi_netlink_io (struct multi_context *m, struct netlink_socket *n);
void netlink_io (struct netlink_socket *n);

#endif /* FORWARD_H */
