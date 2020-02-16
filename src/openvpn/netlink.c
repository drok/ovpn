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
               .nl_groups=RTMGRP_IPV4_ROUTE,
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

  // addr.nl_family = AF_NETLINK;
  // addr.nl_groups = RTMGRP_IPV4_ROUTE;

  if (bind(sd,(struct sockaddr *)&netlink->addr,sizeof(netlink->addr)) < 0) {
    msg (M_ERR, "NETLINK: Cannot bind NETLINK socket");
    netlink_socket_close(sd);
    sd=-1;
  }

  return sd;
}


void init_netlink (struct context *c)
{
  ASSERT(netlink == NULL);
  netlink = &netlink_state;
  netlink->sd = -1;
  dmsg(D_NETLINK_DEBUG, "NETLINK: init");
}

void open_netlink (struct context *c)
{
  ASSERT(netlink != NULL);
  dmsg(D_NETLINK_DEBUG, "NETLINK: open");
  netlink->sd = create_socket_netlink();
}

void close_netlink ()
{
  ASSERT(netlink);
  dmsg(D_NETLINK_DEBUG, "NETLINK: close");
  netlink_socket_close(netlink->sd);
}
void free_netlink ()
{
  ASSERT(netlink);
  dmsg(D_NETLINK_DEBUG, "NETLINK: free");
  netlink = NULL;
}
static inline void
mroute_get_in_addr_t (struct mroute_addr *ma, const in_addr_t src, unsigned int mask)
{
  if (ma)
    {
      ma->type = MR_ADDR_IPV4 | mask;
      ma->netbits = 0;
      ma->len = 4;
      *(in_addr_t*)ma->addr = src;
    }
}

static inline void
mroute_get_in6_addr (struct mroute_addr *ma, const struct in6_addr src, unsigned int mask)
{
  if (ma)
    {
      ma->type = MR_ADDR_IPV6 | mask;
      ma->netbits = 0;
      ma->len = 16;
      *(struct in6_addr *)ma->addr = src;
    }
}

/*
 * Get client instance based on virtual address.
 */
static struct multi_instance *
multi_get_instance_by_gateway_addr (struct multi_context *m,
				    const struct mroute_addr *addr)
{
  struct multi_route *route;
  struct multi_instance *ret = NULL;

  /* check for local address */
  if (mroute_addr_equal (addr, &m->local)) {
	return NULL;
  }

  route = (struct multi_route *) hash_lookup (m->vhash, addr);

  /* does host route (possible cached) exist? */
  if (route && (ret = balancer_get_host_route_instance(&route->balancer)) != NULL)
    {
      route->last_reference = now;
    }

#ifdef ENABLE_DEBUG
  if (check_debug_level (D_NETLINK_DEBUG))
    {
      struct gc_arena gc = gc_new ();
      const char *addr_text = mroute_addr_print (addr, &gc);
      if (ret)
	{
	  dmsg (D_NETLINK_DEBUG, "GET INST BY VIRT: %s -> %s via %s",
	       addr_text,
	       multi_instance_string (ret, false, &gc),
	       mroute_addr_print (&route->addr, &gc));
	}
      else
	{
	  dmsg (D_NETLINK_DEBUG, "GET INST BY VIRT: %s [failed] srctype=%u",
	       addr_text, addr->type);
	}
      gc_free (&gc);
    }
#endif

  ASSERT (!(ret && ret->halt));
  return ret;
}


static void
netlink_routes(struct multi_context *m, struct nlmsghdr *nlh, int received_bytes)
{
    char    destination_address[32] = {0};
    char    gateway_address[32] = {0};
    bool    havemetric;
    __u32   metric;
    int	    deviceidx;
    struct  mroute_addr gateway;	/* client (gateway address) */
    struct  iroute dst;
    struct  mroute_addr dst_mroute;
    struct  multi_instance *mi;  /* client's multi instance */
    struct  rtmsg *route_entry;  /* This struct repr/initesent a route entry
                                    in the routing table */
    struct  rtattr *route_attribute; /* This struct contain route
                                            attributes (route type) */
    int     route_attribute_len = 0;
    in_addr_t	tmp_in;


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

        /* We are just intrested in main routing table */
        if (route_entry->rtm_table != RT_TABLE_MAIN)
            continue;

        

        /* Get the route atttibutes len */
        route_attribute_len = RTM_PAYLOAD(nlh);
	havemetric = false;
	deviceidx = -1;
	metric = 0;

        /* Loop through all attributes of route_entry*/
        for (route_attribute = (struct rtattr *) RTM_RTA(route_entry) ; 
		RTA_OK(route_attribute, route_attribute_len);
            route_attribute = RTA_NEXT(route_attribute, route_attribute_len))
        {
            /* Get the destination address */
            if (route_attribute->rta_type == RTA_DST)
            {
                inet_ntop(route_entry->rtm_family, RTA_DATA(route_attribute),
                        destination_address, sizeof(destination_address));
		dst.network = ntohl(((struct in_addr *)RTA_DATA(route_attribute))->s_addr);
		dst.netbits = route_entry->rtm_dst_len;

		tmp_in = ((struct in_addr *)RTA_DATA(route_attribute))->s_addr;
		mroute_get_in_addr_t (&dst_mroute, tmp_in, 0);
		dst_mroute.netbits = route_entry->rtm_dst_len;
		dst_mroute.type |= MR_WITH_NETBITS;
            }
            /* Get the gateway (Next hop) */
            else if (route_attribute->rta_type == RTA_GATEWAY)
            {
                inet_ntop(route_entry->rtm_family, RTA_DATA(route_attribute),
                        gateway_address, sizeof(gateway_address));
		tmp_in = ((struct in_addr *)RTA_DATA(route_attribute))->s_addr;
		mroute_get_in_addr_t (&gateway, tmp_in, 0);

            }
            else if (route_attribute->rta_type == RTA_MULTIPATH)
            {
	     dmsg (D_NETLINK_ERRORS, "NETLINK: Received MULTIPATH route, attempting to handle it --- : %s:%u %s", __FILE__, __LINE__, __FUNCTION__);
	     struct rtnexthop *nh;
	     int len;
	     struct rtattr *nh_attribute;
	     for (len = RTA_PAYLOAD (route_attribute), nh = RTA_DATA (route_attribute);
		     RTNH_OK (nh, len);
		     len -= NLMSG_ALIGN (nh->rtnh_len), nh = RTNH_NEXT (nh))
	      {
	       nh_attribute = RTNH_DATA (nh);
	       /* If this nethop is through my tun */
	       if (nh->rtnh_ifindex == m->top.c1.tuntap->ifindex)
		{
		 if (nh_attribute->rta_type == RTA_GATEWAY)
		  {
		   inet_ntop (route_entry->rtm_family, RTA_DATA (nh_attribute),
			      gateway_address, sizeof (gateway_address));
		   tmp_in = ((struct in_addr *) RTA_DATA (nh_attribute))->s_addr;
		   mroute_get_in_addr_t (&gateway, tmp_in, 0);


		   if (route_entry->rtm_flags & RTM_F_CLONED && route_entry->rtm_type == RTN_MULTICAST)
		    {
		     //fprintf(fp, " %s", ll_index_to_name(nh->rtnh_ifindex));
		     //if (nh->rtnh_hops != 1)
		     //  fprintf(fp, "(ttl>%d)", nh->rtnh_hops);
		    }
		   else
		    {
		     //fprintf(fp, " dev %s", ll_index_to_name(nh->rtnh_ifindex));
		     //fprintf(fp, " weight %d", nh->rtnh_hops+1);

		     mi = multi_get_instance_by_gateway_addr (m, &gateway);
		     dmsg (D_NETLINK_DEBUG, "NETLINK: --------- %s (op=%u) multihop route to %s/%u via gateway %s weight %d device=%d instance %p mytun=%d\n",
			   (nlh->nlmsg_type == RTM_NEWROUTE) ? "Adding" :
			   (nlh->nlmsg_type == RTM_DELROUTE) ? "Deleting" : "Unhandled op",
			   nlh->nlmsg_type,
			   destination_address, route_entry->rtm_dst_len, gateway_address, nh->rtnh_hops + 1, nh->rtnh_ifindex, mi,
			   m->top.c1.tuntap->ifindex);
		     if (nlh->nlmsg_type == RTM_NEWROUTE)
		      {
      #if 1
		       if (mi && TUNNEL_TYPE (mi->context.c1.tuntap) == DEV_TYPE_TUN)
			{
			 if (route_entry->rtm_family == AF_INET)
			  {
			   // XXX should I add it to the mi options list ?
			   // Then when the client disconnects, it would be removed
			   // from the hash list
			   multi_add_iroute (m, mi, &dst);
			  }
			 else if (route_entry->rtm_family == AF_INET6)
			  {
			   //    			mroute_helper_add_iroute6 (m, mi, ir6);
			  }

			}
      #endif
		      }
		     else if (nlh->nlmsg_type == RTM_DELROUTE)
		      {
      #if 1
		       if (mi && TUNNEL_TYPE (mi->context.c1.tuntap) == DEV_TYPE_TUN)
			{
			 if (route_entry->rtm_family == AF_INET)
			  {
			   // XXX Should I delete it from the mi options list?
			   if (multi_unlearn_addr (m, mi, &dst_mroute))
			    {
			     mroute_helper_del_iroute (m->route_helper, &dst);
			    }
			   else
			    {

			    }

			  }
			 else if (route_entry->rtm_family == AF_INET6)
			  {
			   //			mroute_helper_del_iroute6 (m->route_helper, ir6);
			  }
			}
      #endif
		      }

		    }
		  }
		}
	      }
	    }
	    //XXX Need RTA_MULTIPATH support (nexthop)
            else if (route_attribute->rta_type == RTA_PRIORITY)
            {
	        havemetric = true;
                metric = *(__u32*)RTA_DATA(route_attribute);
            }
            else if (route_attribute->rta_type == RTA_OIF)
            {
                deviceidx = *(int*)RTA_DATA(route_attribute);
            }
        }
        /* Now we can dump the routing attributes */
        if (deviceidx == m->top.c1.tuntap->ifindex) {
      struct gc_arena gc = gc_new ();
	  if (nlh->nlmsg_type == RTM_DELROUTE) {
	      mi = multi_get_instance_by_gateway_addr (m, &gateway);
	      dmsg(D_NETLINK_DEBUG, "NETLINK: Deleting route to destination --> %s/%u and gateway %s metric %d (have metric=%d) device=%d instance %p\n",
		  destination_address, route_entry->rtm_dst_len, gateway_address, metric, havemetric, deviceidx, mi);
	      if (mi && TUNNEL_TYPE (mi->context.c1.tuntap) == DEV_TYPE_TUN) {
		if (route_entry->rtm_family == AF_INET)
		    {
		    // XXX Should I delete it from the mi options list?
			  if (multi_unlearn_addr(m, mi, &dst_mroute)) {
				  mroute_helper_del_iroute (m->route_helper, &dst);
			   } else {
			    }

		    } else if (route_entry->rtm_family == AF_INET6) {
//			mroute_helper_del_iroute6 (m->route_helper, ir6);
		    }
	      }
	  }
	  if (nlh->nlmsg_type == RTM_NEWROUTE) {
	      mi = multi_get_instance_by_gateway_addr (m, &gateway);
	      dmsg(D_NETLINK_DEBUG, "NETLINK: --------- Adding route to destination --> %s/%u and gateway %s metric %d (have metric=%d) device=%d instance %p mytun=%d\n",
			      destination_address, route_entry->rtm_dst_len, gateway_address, metric, havemetric, deviceidx, mi,
				  m->top.c1.tuntap->ifindex);
	      if (mi) {
		if (route_entry->rtm_family == AF_INET)
		    {
			// XXX should I add it to the mi options list ?
			// Then when the client disconnects, it would be removed
			// from the hash list
			multi_add_iroute(m, mi, &dst);
		    } else if (route_entry->rtm_family == AF_INET6) {
//    			mroute_helper_add_iroute6 (m, mi, ir6);
		    }

	      }
	  }
      gc_free (&gc);
	}
    }

}


#define BUFFER_SIZE 4095

void multi_netlink_io(struct multi_context *m, struct netlink_socket *netlink)
{
  int     received_bytes = 0;
  char    buffer[BUFFER_SIZE];
  struct  nlmsghdr *nlh;
  dmsg(D_NETLINK_DEBUG, "NETLINK: multi io");

  received_bytes = recv(netlink->sd, buffer, sizeof(buffer), 0);
  if (received_bytes < 0)
	dmsg(D_NETLINK_DEBUG, "NETLINK: error in recv");
  /* cast the received buffer */
  nlh = (struct nlmsghdr *) buffer;
  /* If we received all data ---> break */
  if (nlh->nlmsg_type == NLMSG_DONE)
      netlink_routes(m, nlh, received_bytes);
  /* We are just intrested in Routing information */
  if (netlink->addr.nl_groups == RTMGRP_IPV4_ROUTE)
      netlink_routes(m, nlh, received_bytes);

}

void netlink_io(struct netlink_socket *netlink)
{

}
