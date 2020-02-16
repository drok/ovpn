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


void
balancer_init (struct multi_balancer *mb)
{
    mb->instance = NULL;
    mb->vinst = NULL;
}

/* Find if a particular instance is on the balancer list
 */
struct multi_instance *
balancer_find_instance (struct multi_route *route, struct multi_instance *mi)
{
 ASSERT (0);
 return NULL;
}

/* Add a new instance to a route, to be blanced with
 */
void
balancer_add_instance (struct multi_balancer *mb, struct multi_instance *mi)
{

 if (mb->vinst == NULL && mb->instance == NULL)

  mb->instance = mi;
 else
  {
   // if the has has not yet been initialized and there is one instance,
   // convert to a hash
   if (mb->instance != NULL)
    {
     mb->vinst = hash_init (1,
			    get_random (),
			    mroute_addr_hash_function,
			    mroute_addr_compare_function);
     hash_add (mb->vinst, &mb->instance->real, mb->instance, false);
     hash_iterator_init(mb->vinst, &mb->selector);
     mb->instance = NULL;
    }
   if (!hash_add (mb->vinst, &mi->real, mi, false))
    {
	struct gc_arena gc = gc_new ();
     msg (D_MULTI_LOW, "MULTI: unable to add real address [%s] to balancer hash table",
	  mroute_addr_print (&mi->real, &gc));
     gc_free (&gc);

    }
  }
 multi_instance_inc_refcount (mi);
}

/* Add a an instance from route's balancer
 */
void
balancer_delete_instance (struct multi_balancer *mb, struct multi_instance *mi)
{
 if (mb->instance == NULL)
  hash_remove_by_value (mb->vinst, mi);
 else if (mb->instance == mi)
  mb->instance = NULL;
 if (mb->vinst && hash_n_elements (mb->vinst) == 0)
  {
   hash_free (mb->vinst);
   mb->vinst = NULL;
  }
 multi_instance_dec_refcount (mi);
}

bool
balancer_is_empty (struct multi_balancer *mb)
{
 if (mb->instance == NULL && (mb->vinst == NULL || hash_n_elements (mb->vinst) == 0))
  return true;
 return false;
}

void
balancer_foreach (struct multi_balancer *mb, void (*action)(struct hash_iterator *hi, struct multi_instance *mi, void *arg), void *arg)
{
 struct hash_iterator hi;
 struct hash_element *he;
 if (mb->instance)
  action (NULL, mb->instance, arg);
 else if (mb->vinst)
  {
   hash_iterator_init (mb->vinst, &hi);
   while ((he = hash_iterator_next (&hi)) != NULL)
    {
     action (&hi, he->value, arg);
    }
   hash_iterator_free (&hi);
  }
}


#if P2MP_SERVER


#endif
