/**
 * @file Header file for server-mode related structures and functions.
 */
#ifndef BALANCER_H
#define	BALANCER_H

#if P2MP_SERVER

#include "syshead.h"
#include "error.h"
#include <sys/queue.h>

struct multi_instance;
struct hash;
struct hash_iterator;
struct hash_element;
struct multi_route;

/*
 *  set of instances responsible for a route
 */
struct balancer_instance {
    LIST_ENTRY(balancer_instance) entries;
    struct multi_instance *ptr;
}; 

struct multi_balancer {
    LIST_HEAD(balancer_list, balancer_instance) instance_list;
    struct balancer_instance *selector;
    // struct hash *vinst;
    // struct hash_iterator selector;
    //int    balancer_min_weight;
};

void   balancer_init (struct multi_balancer *mb);

/* Find if a particular instance is on the balancer list
 */
struct multi_instance *balancer_find_instance(struct multi_route *route, struct multi_instance *mi);

/* Add a new instance to a route, to be blanced with
 */
bool   balancer_add_instance(struct multi_balancer *mb, struct multi_instance *mi);

/* Delete an instance from route's balancer, searching through the list.
 */
void   balancer_delete_instance(struct multi_balancer *mb, struct multi_instance *mi);
/* Delete an instance when its entry pointer is knwown
 */
void   balancer_delete_entry(struct multi_balancer *mb, struct balancer_instance *entry);
/* Run a function
 * on every instance in a balancer
 */
void   balancer_foreach(struct multi_balancer *mb, void (*action)(struct balancer_instance *hi, struct multi_instance *mi, void *arg), void *arg);

/* Return true if no instances exist in this balancer
 */
bool   balancer_is_empty(struct multi_balancer *mb);




#endif


#endif	/* BALANCER_H */

