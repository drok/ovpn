#ifdef HAVE_CONFIG_H
#include "config.h"
#elif defined(_MSC_VER)
#include "config-msvc.h"
#endif

#include "syshead.h"

#include "multi.h"
#include "push.h"
#include "misc.h"
#include "otime.h"
#include "gremlin.h"
#include "mstats.h"

#include "memdbg.h"

#include "forward-inline.h"
#include "pf-inline.h"


#if P2MP_SERVER

void
balancer_init (struct multi_balancer *mb)
{
  LIST_INIT(&mb->instance_list);
  mb->selector = NULL;
}

/* Find if a particular instance is on the balancer list
 */
struct multi_instance *
balancer_find_instance (struct multi_route *route, struct multi_instance *mi)
{
  struct balancer_instance *i;
  for (i = LIST_FIRST(&route->balancer.instance_list);
       i != NULL;
       i = LIST_NEXT(i, entries))
    {
      if (mi == i->ptr)
        break;
    }
  return i != NULL ? i->ptr : NULL;
}
/* Add a new instance to a route, to be blanced with
 */
bool
balancer_add_instance(struct multi_balancer *mb, struct multi_instance *mi) {
  struct balancer_instance *inst;
  ALLOC_OBJ(inst, struct balancer_instance);

  if (inst != NULL) {
     LIST_INSERT_HEAD(&mb->instance_list, inst, entries);
     inst->ptr = mi;
     route_quota_inc (mi);
        multi_instance_inc_refcount(mi);
        if (mb->selector == NULL)
            mb->selector = inst;
    } else {
	struct gc_arena gc = gc_new ();
     msg (D_MULTI_LOW, "MULTI: unable to add real address [%s] to balancer hash table",
	  mroute_addr_print (&mi->real, &gc));
     gc_free (&gc);
        return false;
    }
    return true;
  }
/* Delete one entry from the list of balancer instances
 * no search.
 */
static
void balancer_delete_entry(struct multi_balancer *mb, struct balancer_instance *entry, struct multi_context *m)
{
  LIST_REMOVE(entry, entries);
  if (entry == mb->selector)
    mb->selector = LIST_NEXT(entry, entries);
  multi_instance_dec_refcount(m, entry->ptr);
  free(entry);
}

/* Delete an instance from route's balancer, searching for a match
 * returns true if an instance was found
 */
bool
balancer_delete_instance(struct multi_balancer *mb, struct multi_instance *mi, struct multi_context *m) {
  bool found=false;

  struct balancer_instance *i, *next;
    for (i = LIST_FIRST(&mb->instance_list); i != NULL; i = next)
      {
        next = LIST_NEXT(i, entries);
        if (mi == i->ptr)
          {
            found=true;
            route_quota_dec(mi);
            balancer_delete_entry(mb, i, m);
          }
      }
    return found;
}

/* Delete all entries from a balancer
 */
void
balancer_clear(struct multi_balancer *mb, struct multi_context *m)
{

  struct balancer_instance *i, *next;
    for (i = LIST_FIRST(&mb->instance_list); i != NULL; i = next)
      {
        next = LIST_NEXT(i, entries);
        route_quota_dec(i->ptr);
        balancer_delete_entry(mb, i, m);
      }
}

bool
balancer_is_empty (struct multi_balancer *mb)
{

  return LIST_EMPTY(&mb->instance_list);
}

void
balancer_foreach (struct multi_balancer *mb, void (*action)(struct balancer_instance *hi, struct multi_instance *mi, void *arg), void *arg)
{
  struct balancer_instance *i, *next;
  if (mb->instance_list.lh_first)
      for (i = LIST_FIRST(&mb->instance_list); i != NULL; i = next)
        {
          /* save the next pointer, so if action deletes the
           * current node, *i will not be dereferenced after free
           */
          next = LIST_NEXT(i, entries);
          action (i, i->ptr, arg);
        }
}

#endif
