#ifdef HAVE_CONFIG_H
#include "config.h"
#elif defined(_MSC_VER)
#include "config-msvc.h"
#endif

#include "syshead.h"

#include "multi.h"

#include "openvpn.h"
#include "netlink.h"
#include <linux/rtnetlink.h>

struct netlink_socket *netlink = NULL; /* GLOBAL */
static struct netlink_socket netlink_state = {
	.addr = {
               .nl_family=AF_NETLINK,
               .nl_groups=RTMGRP_IPV4_ROUTE | RTMGRP_IPV6_ROUTE,
  },
};

static void
netlink_socket_close(socket_descriptor_t ns)
{
	openvpn_close_socket(ns);
}

static socket_descriptor_t
create_socket_netlink (void)
{
  socket_descriptor_t sd;

  if ((sd = socket (AF_NETLINK, SOCK_RAW, NETLINK_ROUTE)) < 0)
    msg (M_ERR, "NETLINK: Cannot create NETLINK socket");

  if (bind(sd,(struct sockaddr *)&netlink->addr,sizeof(netlink->addr)) < 0) {
    msg (M_ERR, "NETLINK: Cannot bind NETLINK socket");
    netlink_socket_close(sd);
    sd=-1;
  }

  return sd;
}


void init_netlink (struct context *c)
{
  assert(netlink == NULL);
  netlink = &netlink_state;
  netlink->sd = -1;
  dmsg(D_NETLINK_DEBUG, "NETLINK: init");
}

void open_netlink (struct context *c)
{
  assert(netlink != NULL);
  dmsg(D_NETLINK_DEBUG, "NETLINK: open");
  netlink->sd = create_socket_netlink();
}

void close_netlink ()
{
  assert(netlink);
  dmsg(D_NETLINK_DEBUG, "NETLINK: close");
  netlink_socket_close(netlink->sd);
}
void free_netlink ()
{
  assert(netlink);
  dmsg(D_NETLINK_DEBUG, "NETLINK: free");
  netlink = NULL;
}

static void
netlink_pool_learn(struct multi_context *m, 
                   struct  mroute_addr *gateway,
                   struct  mroute_addr *dst,
                   unsigned short nlmsg_type)
{
    if (nlmsg_type == RTM_NEWROUTE)
      {
          ifconfig_pool_add_route(m->ifconfig_pool, gateway, 
            multi_get_route (m, dst, MULTI_ROUTE_STATIC));
      }
    else if (nlmsg_type == RTM_DELROUTE)
      {
         struct multi_route *route = hash_lookup(m->vhash, dst);
         if (route != NULL)
           {
              assert(route->flags & MULTI_ROUTE_STATIC);
              if (gateway == NULL)
                ifconfig_pool_del_routes(m->ifconfig_pool, route);
              else
                ifconfig_pool_del_route(m->ifconfig_pool, gateway, route);
           }
      }
}
/* netlink_learn_route - add one route to vhash tables and ifconfig_pool
 * 
 * metric arg is "metric" for regular routes, "weight" for multihop
 */
static void
netlink_learn_route(struct multi_context *m, 
                   struct  mroute_addr *gateway,
                   struct  mroute_addr *dst,
                   unsigned short nlmsg_type,
                   __u32 metric, 
                   bool multihop)
{
    /* check for local address */
    if (gateway == NULL || !mroute_addr_equal (gateway, &m->local))
      {
       struct multi_route *vroute;
       struct balancer_instance *i;
       struct gc_arena gc = gc_new ();
       const char *dst_str = mroute_addr_print (dst, &gc);
       const char *gateway_str = "";

       netlink_pool_learn(m, gateway, dst, nlmsg_type);

       if (gateway == NULL)
         {
            if (nlmsg_type == RTM_DELROUTE)
              {
                msg (D_NETLINK_MEDIUM, "NETLINK: Deleting %s route to %s (any peer)",
                    multihop ? "multihop" : "static",
                    dst_str);
                if (multi_unlearn_route (m, dst))
                  {
                    mroute_helper_del (m->route_helper, dst->netbits);
                  }
              }
            return;
            
         }

       gateway_str = mroute_addr_print (gateway, &gc);

       vroute = (struct multi_route *) hash_lookup (m->vhash, gateway);

       if (vroute)
         {

          if (balancer_is_empty(&vroute->balancer))
            {
              if (nlmsg_type == RTM_NEWROUTE)
                msg (D_NETLINK_MEDIUM, "NETLINK: Adding %s route to %s via %s (no peer connected) %s %d",
                    multihop ? "multihop" : "static",
                    dst_str,
                    gateway_str,
                    multihop ? "weight" : "metric",
                    metric);
              else if (nlmsg_type == RTM_DELROUTE)
                msg (D_NETLINK_MEDIUM, "NETLINK: Deleting %s route to %s (no peer connected)",
                    multihop ? "multihop" : "static",
                    dst_str);
              else
                msg (D_NETLINK_MEDIUM | M_FATAL, "NETLINK: Unhandled operation %d",
                    nlmsg_type);
            }

          LIST_FOREACH(i, &vroute->balancer, instances)
              {
                if (nlmsg_type == RTM_NEWROUTE)
                  msg (D_NETLINK_MEDIUM, "NETLINK: Adding %s route to %s via %s (%s) %s %d",
                      multihop ? "multihop" : "static",
                      dst_str,
                      gateway_str,
                      i->ptr->msg_prefix,
                      multihop ? "weight" : "metric",
                      metric);
                else if (nlmsg_type == RTM_DELROUTE)
                  msg (D_NETLINK_MEDIUM, "NETLINK: Deleting %s route to %s via %s (%s)",
                      multihop ? "multihop" : "static",
                      dst_str,
                      gateway_str,
                      i->ptr->msg_prefix);
                else
                  msg (D_NETLINK_MEDIUM | M_FATAL, "NETLINK: Unhandled operation %d",
                      nlmsg_type);

                if (nlmsg_type == RTM_NEWROUTE)
                  {
                    multi_learn_addr (m, i->ptr, dst, MULTI_ROUTE_STATIC);
                  }
                else if (nlmsg_type == RTM_DELROUTE)
                  {
                    multi_unlearn_addr (m, i->ptr, dst);
                  }
              }
          } else {
                msg (D_NETLINK_ERRORS, "NETLINK: %s %s route to %s via %s (NOT KNOWN) %s %d",
                    nlmsg_type == RTM_NEWROUTE ? "Ignoting add" : "Ignoring delete",
                    multihop ? "multihop" : "static",
                    dst_str,
                    gateway_str,
                    multihop ? "weight" : "metric",
                    metric);
          }
        gc_free (&gc);
      }
}

static void
netlink_routes(struct multi_context *m, struct nlmsghdr *nlh, int received_bytes)
{
    __u32   metric = UINT_MAX;
    int	    deviceidx;
    struct  mroute_addr gateway;	/* client (gateway address) */
    struct  mroute_addr dst_mroute;
    struct  rtmsg *route_entry;  /* This struct repr/initesent a route entry
                                    in the routing table */
    struct  rtattr *route_attribute; /* This struct contain route
                                            attributes (route type) */
    int     route_attribute_len = 0;


    /* Reading netlink socket data */
    /* Loop through all entries */
    /* For more informations on some functions :
     * http://www.kernel.org/doc/man-pages/online/pages/man3/netlink.3.html
     * http://www.kernel.org/doc/man-pages/online/pages/man7/rtnetlink.7.html
     */

    for ( ; NLMSG_OK(nlh, received_bytes);
                    nlh = NLMSG_NEXT(nlh, received_bytes))
    {
        /* Get the route data */
        route_entry = (struct rtmsg *) NLMSG_DATA(nlh);

        /* We are just intrested in main routing table
         * TODO - support other tables, possibly RTM_{NEW,DEL,GET}RULE
         */
        if (route_entry->rtm_table != RT_TABLE_MAIN)
            continue;

        /* Get the route atttibutes len */
        route_attribute_len = RTM_PAYLOAD(nlh);
	    deviceidx = -1;
	    metric = 0;

        /* Loop through all attributes of route_entry*/
        for (route_attribute = (struct rtattr *) RTM_RTA(route_entry) ; 
		route_entry && RTA_OK(route_attribute, route_attribute_len);
		route_attribute = RTA_NEXT(route_attribute, route_attribute_len))
        {
            /* Get the destination address */
            switch (route_attribute->rta_type) {
                case RTA_DST:
                    mroute_get_addr(&dst_mroute, RTA_DATA(route_attribute),
                        route_entry->rtm_family, MR_WITH_NETBITS);
		            dst_mroute.netbits = route_entry->rtm_dst_len;

                    struct gc_arena gc = gc_new ();
                    const char *dst_str = mroute_addr_print (&dst_mroute, &gc);

                    msg (D_ROUTE, "Netlink route added %s",
                                        dst_str);
                    gc_free (&gc);

                    assert(route_entry->rtm_family != AF_INET6 && "IPv6 netlink routing not implemented");
                    if (route_entry->rtm_family == AF_INET6) {
                        if (m->top.options.ifconfig_ipv6_netbits != route_entry->rtm_dst_len) {
                                msg (D_ROUTE, "Netlink ipv6 route added with wrong netbits (%d instead of %d). Ignoring.",
                                route_entry->rtm_dst_len, m->top.options.ifconfig_ipv6_netbits);
                                /* Stop processing this route */
                                route_entry = NULL;
                        }
                    }
                break;

                case RTA_GATEWAY:
                    /* Get the gateway (Next hop) */
                    mroute_get_addr(&gateway, RTA_DATA(route_attribute),
                        route_entry->rtm_family, 0);
                break;

                case RTA_MULTIPATH:
                {
                    struct rtnexthop *nh;
                    int len;
                    struct rtattr *nh_attribute;

                        if (nlh->nlmsg_flags & NLM_F_REPLACE)
                        {
                            netlink_learn_route(m, NULL, &dst_mroute,
                                RTM_DELROUTE, 0, true);
                        }

                    for (len = RTA_PAYLOAD (route_attribute), nh = RTA_DATA (route_attribute);
                        RTNH_OK (nh, len);
                        len -= NLMSG_ALIGN (nh->rtnh_len), nh = RTNH_NEXT (nh))
                    {
                        nh_attribute = RTNH_DATA (nh);
                        /* If this nethop is through my tun */
                            if (nh_attribute->rta_type == RTA_GATEWAY)
                        {
                            mroute_get_addr(&gateway, RTA_DATA(nh_attribute),
                                            route_entry->rtm_family, 0);

                            if (route_entry->rtm_flags & RTM_F_CLONED && route_entry->rtm_type == RTN_MULTICAST)
                                {
                                }
                            else
                                {
                                    if (nh->rtnh_ifindex == m->top.c1.tuntap->ifindex)
                                    {
                                        netlink_learn_route(m, &gateway, &dst_mroute,
                                            nlh->nlmsg_type, nh->rtnh_hops + 1, true);
                                    }

                                }
                        }
                    }
                }
                break;

                case RTA_PRIORITY:
                    metric = *(__u32*)RTA_DATA(route_attribute);
                break;

                case RTA_OIF:
                    deviceidx = *(int*)RTA_DATA(route_attribute);
                break;
            }
        }
        if (!route_entry)
            continue;
        if (deviceidx == m->top.c1.tuntap->ifindex)
        {
            if (nlh->nlmsg_flags & NLM_F_REPLACE)
            {
              netlink_learn_route(m, NULL, &dst_mroute, 
                   RTM_DELROUTE, 0, false);
            }
          netlink_learn_route(m, &gateway, &dst_mroute,
                nlh->nlmsg_type, metric, false);
	    }
    }
}


#define BUFFER_SIZE 4095

void multi_netlink_io(struct multi_context *m, struct netlink_socket *netlink)
{
  int     received_bytes = 0;
  char    buffer[BUFFER_SIZE];
  struct  nlmsghdr *nlh;

  received_bytes = recv(netlink->sd, buffer, sizeof(buffer), 0);
  if (received_bytes < 0)
	msg(D_NETLINK_ERRORS, "NETLINK: error in recv");
  /* cast the received buffer */
  nlh = (struct nlmsghdr *) buffer;

  assert((nlh->nlmsg_flags & NLM_F_MULTI) == 0);

  /* If we received all data ---> break */
  /* We are just intrested in Routing information */
      netlink_routes(m, nlh, received_bytes);

}

void netlink_io(struct netlink_socket *netlink)
{

}
