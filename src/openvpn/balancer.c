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

/* Find if a particular instance is on the balancer list
 */
struct multi_instance *
balancer_find_instance (struct multi_balancer *mb, struct multi_instance *mi)
{
  struct balancer_instance *i;
  LIST_FOREACH(i, mb, instances)
    {
      if (mi == i->ptr)
        return i->ptr;
    }
  return NULL;
}
/* Add a new instance to a route, to be blanced with
 */
bool
balancer_add_instance(struct multi_balancer *mb, struct multi_instance *mi)
{
  struct balancer_instance *i;
  /* Check if already present.
   * This can happen if the kernel receives several "ip route replace"
   */
  LIST_FOREACH(i, mb, instances)
    {
      if (mi == i->ptr)
        {
          return false;
        }
    }

  ALLOC_OBJ(i, struct balancer_instance);

  if (i != NULL)
    {
      LIST_INSERT_HEAD(mb, i, instances);
      i->ptr = mi;
      route_quota_inc (mi);
      multi_instance_inc_refcount(mi);
    }
  else
    {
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
void balancer_delete_entry(struct multi_balancer *mb, struct balancer_instance *entry, struct multi_context *m)
{
  if (LIST_FIRST(mb) == entry)
    LIST_FIRST(mb) = LIST_NEXT(entry, instances);
  LIST_REMOVE(entry, instances);
  multi_instance_dec_refcount(m, entry->ptr);
  ASSERT(balancer_is_empty(mb) || entry->ptr->refcount != 0);
  free(entry);
}

/* Delete an instance from route's balancer, searching for a match
 * returns true if an instance was found
 */
bool
balancer_delete_instance(struct multi_balancer *mb, struct multi_instance *mi, struct multi_context *m)
{
  struct balancer_instance *i;
  LIST_FOREACH(i, mb, instances)
    {
      if (mi == i->ptr)
        {
          route_quota_dec(mi);
          balancer_delete_entry(mb, i, m);
          return true;
        }
    }
  return false;
}

/* Delete all entries from a balancer
 */
void
balancer_clear(struct multi_balancer *mb, struct multi_context *m)
{

  struct balancer_instance *i, *last = NULL;
  LIST_FOREACH(i, mb, instances)
    {
      route_quota_dec(i->ptr);
      multi_instance_dec_refcount(m, i->ptr);
      free(last);
      last = i;
    }
  free(last);
  LIST_INIT(mb);
}

#if defined(BALANCER_REAPING) && defined(NEVER)
void
balancer_foreach (struct multi_balancer *mb, void (*action)(struct balancer_instance *hi, struct multi_instance *mi, void *arg), void *arg)
{
  struct balancer_instance *i, *next;
  if (!LIST_EMPTY(mb))
      for (i = LIST_FIRST(mb); i != NULL; i = next)
    {
          /* save the next pointer, so if action deletes the
           * current node, *i will not be dereferenced after free
           */
          next = LIST_NEXT(i, instances);
          action (i, i->ptr, arg);
    }
}
#else
void
balancer_foreach (struct multi_balancer *mb, void (*action)(struct multi_instance *mi, void *arg), void *arg)
{
  struct balancer_instance *i;
  LIST_FOREACH(i, mb, instances)
    {
      action (i->ptr, arg);
    }
}
#endif

#endif
