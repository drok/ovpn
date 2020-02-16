/**
 * @file Header file for server-mode related structures and functions.
 */
#ifndef BALANCER_H
#define	BALANCER_H

#if P2MP_SERVER

#include "syshead.h"
#include "error.h"

struct multi_instance;
struct hash;
struct hash_iterator;
struct hash_element;
struct multi_route;

/*
 *  set of instances responsible for a route
 */
struct multi_balancer {
    struct multi_instance *instance;    /* If only only instance, save it here
                                         * and save all the hash search
                                         */
    struct hash *vinst;
    struct hash_iterator selector;
    //int    balancer_min_weight;
};

void   balancer_init (struct multi_balancer *mb);

/* Find if a particular instance is on the balancer list
 */
struct multi_instance *balancer_find_instance(struct multi_route *route, struct multi_instance *mi);

/* Add a new instance to a route, to be blanced with
 */
void   balancer_add_instance(struct multi_balancer *mb, struct multi_instance *mi);

/* Add a an instance from route's balancer
 */
void   balancer_delete_instance(struct multi_balancer *mb, struct multi_instance *mi);
/* Run a function
 * on every instance in a balancer
 */
void   balancer_foreach(struct multi_balancer *mb, void (*action)(struct hash_iterator *hi, struct multi_instance *mi, void *arg), void *arg);

/* Return true if no instances exist in this balancer
 */
bool   balancer_is_empty(struct multi_balancer *mb);




#endif


#endif	/* BALANCER_H */

