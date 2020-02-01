/**
 * @file Header file for server-mode related structures and functions.
 */
#ifndef BALANCER_H
#define	BALANCER_H

#if P2MP_SERVER

#include "syshead.h"
#include "error.h"
#include <sys/queue.h>

#define BALANCER_REAPING

struct multi_instance;
struct hash;
struct hash_iterator;
struct hash_element;
struct multi_route;

/*
 *  set of instances responsible for a route
 */
struct balancer_instance {
    LIST_ENTRY(balancer_instance) instances;
    struct multi_instance *ptr;
};
/*
struct multi_balancer {
    LIST_HEAD(balancer_list, balancer_instance) instance_list;
    struct balancer_instance *selector;
    // struct hash *vinst;
    // struct hash_iterator selector;
    //int    balancer_min_weight;
};
*/
LIST_HEAD(multi_balancer, balancer_instance);

#define balancer_init LIST_INIT

#define balancer_is_empty LIST_EMPTY

#if !defined(BALANCER_REAPING)
#define balancer_select(b) (LIST_FIRST(b)->ptr)
#endif

/* Delete all entries from a balancer
 */
void
balancer_clear(struct multi_balancer *mb, struct multi_context *m);

/* Find if a particular instance is on the balancer list
 */
struct multi_instance *balancer_find_instance(struct multi_balancer *mb, struct multi_instance *mi);

/* Add a new instance to a route, to be blanced with
 */
bool   balancer_add_instance(struct multi_balancer *mb, struct multi_instance *mi);

/* Delete one entry from the list of balancer instances
 * no search.
 */
void balancer_delete_entry(struct multi_balancer *mb, struct balancer_instance *entry, struct multi_context *m);

/* Delete an instance from route's balancer, searching through the list.
 */
bool   balancer_delete_instance(struct multi_balancer *mb, struct multi_instance *mi, struct multi_context *m);


/* Run a function
 * on every instance in a balancer
 */
#if defined(BALANCER_REAPING)
void   balancer_foreach(struct multi_balancer *mb, void (*action)(struct multi_instance *mi, void *arg), void *arg);
#else
void   balancer_foreach(struct multi_balancer *mb, void (*action)(struct multi_instance *mi, void *arg), void *arg);
#endif


#endif

/* Returns the instance only if it is the only one.
 * Ie, no balancing is done.
 * This is done to get the instance responsible for new routes
 */
static inline struct multi_instance *
balancer_get_host_route_instance(struct multi_balancer *mb)
{
  /* If more or fewer than one entry, this is not a host route */
  ASSERT(!LIST_EMPTY(mb));
  ASSERT(LIST_NEXT(LIST_FIRST(mb), instances) != NULL);
  return LIST_FIRST(mb)->ptr;
}


#endif	/* BALANCER_H */

