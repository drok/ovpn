#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <setjmp.h>
#include <cmocka.h>
#include <getopt.h>

#include "syshead.h"

#include "mtu.h"

#if defined(PA_BRACKET)
/* In 2.1, at bda8d3, buf_printf was changed from returning void to bool
 * Use PA_BRACKET which was defined in buffer.h before this change to detect
 * which flavour is declared in buffer.h
 */
bool
buf_printf (struct buffer *buf, const char *format, ...)
#else
void
buf_printf (struct buffer *buf, const char *format, ...)
#endif
{
#if defined(PA_BRACKET)
  int ret = false;
#endif
  if (buf_defined (buf))
    {
      va_list arglist;
      uint8_t *ptr = BEND (buf);
      int cap = buf_forward_capacity (buf);

      if (cap > 0)
	{
	  int stat;
	  va_start (arglist, format);
	  stat = vsnprintf ((char *)ptr, cap, format, arglist);
	  va_end (arglist);
	  *(buf->data + buf->capacity - 1) = 0; /* windows vsnprintf needs this */
	  buf->len += (int) strlen ((char *)ptr);
#if defined(PA_BRACKET)
	  if (stat >= 0 && stat < cap)
	    ret = true;
#endif
	}
    }
#if defined(PA_BRACKET)
  return ret;
#endif
}

#include "socket.h"

const int proto_overhead[] = { /* indexed by PROTO_x */
  IPv4_UDP_HEADER_SIZE,
  IPv4_TCP_HEADER_SIZE,
  IPv6_UDP_HEADER_SIZE,
#if defined(IPv6_TCP_HEADER_SIZE)
  IPv6_TCP_HEADER_SIZE,
#endif
};
#define my_proto_overhead proto_overhead

static const char *
proto_name_str(int proto)
{
  switch (proto)
    {
      case 0: return "UDPv4";
      case 1: return "TCPv4";
      case 2: return "UDPv6";
      case 3: return "TCPv6";
    }
  return "OTHER";
}

/* Backwards compatibility tweaks (#if .. #elif ladder in descending order)
 * Allow some new tests to run against obsoleted interfaces.
 * Ie, how to run 2.new tests on 2.old libraries?
 */
#if defined(IMPLEMENTATION_mtu2)
#elif defined(IMPLEMENTATION_2_4)
/* At 2.4, a new function was added:
 * frame_init_mssfix(struct frame *frame, const struct options *options)
 */
#elif defined(IMPLEMENTATION_2_0)
#endif

/* Forward compatibility tweaks (#if .. #elif ladder in ascending order)
 * Later revision implementations normally assume all lower revisions are still
 * implemented, ie, new functions are added, but not removed.
 * If in some future branch, 2_0 is completely removed, the new assumption
 * in that branch will be that the API is 2.2, while all the other branches
 * can still use the 2.0 API.
 *
 * Instead of thinking about fwd compatibility, it may be easier to update the
 * test to the latest version, and update the backward-compatibility tweak
 * section.
 */
#if defined(IMPLEMENTATION_2_0)
/* How to test the equivalent of frame_init_mssfix?
 */

uint8_t print_buffer[1024];

struct buffer
alloc_buf_gc (size_t size, struct gc_arena *gc)
{
  struct buffer buf;
  CLEAR(buf);

  ASSERT (sizeof(print_buffer) >= size && "print buffer is large enough");

  buf.capacity = (int)size;
  buf.offset = 0;
  buf.len = 0;
  buf.data = print_buffer;

  assert_false (!!"Unexpected call to alloc_buf_gc()");

  return buf;
}

struct buffer
alloc_buf (size_t size)
{
  struct buffer buf;
  CLEAR(buf);

  buf.capacity = (int)size;
  buf.offset = 0;
  buf.len = 0;

  buf.data = NULL;

  assert_false (!!"Unexpected call to alloc_buf()");

  return buf;
}

void
x_gc_free (struct gc_arena *a)
{
}

void *
#ifdef DMALLOC
gc_malloc_debug (size_t size, bool clear, struct gc_arena *a, const char *file, int line)
#else
gc_malloc (size_t size, bool clear, struct gc_arena *a)
#endif
{
  assert_false (!!"Unexpected call to gc_malloc()");
  return print_buffer;
}
void
buf_rmtail (struct buffer *buf, uint8_t remove)
{
  assert_false (!!"Unexpected call to buf_rmtail()");
}
#elif defined(IMPLEMENTATION_2_4)
#elif defined(IMPLEMENTATION_mtu2)
#endif

struct mystate {
  /* Frame under test. */
  struct frame  frame;

  /* Test Stimulus */
  struct inputs {
    bool        discovered_pmtu;
    uint16_t    PMTU;
    uint16_t    TLS_AUTH_SIZE;
    int         PROTO;

    int         num_acks;
    uint16_t    link_headroom;

#if defined(ENABLE_LZO)
    uint16_t    lzo_headroom;
#endif
#if defined(ENABLE_FRAGMENT)
    uint16_t    fragment_headroom;
#endif
    uint16_t    headroom;
    uint16_t    overhead;
    uint16_t    alignment;
  } inputs;
};

static void fuzzit (struct mystate *s)
{
    bp++;
    s->inputs.discovered_pmtu = rand() & 1;
    if (s->inputs.discovered_pmtu)
      s->inputs.PMTU = 300 + (rand() % 10) * 211;
    else
#if defined(LINK_MTU_STARTUP)
      s->inputs.PMTU = LINK_MTU_STARTUP;
#else
      s->inputs.PMTU = LINK_MTU_DEFAULT;
#endif

    s->inputs.TLS_AUTH_SIZE = rand() % 42;
    s->inputs.PROTO = rand() % SIZE(my_proto_overhead);

    s->inputs.num_acks = rand() % 2;
    s->inputs.link_headroom = (rand() %2) * 10; /* socks5 headroom */

#if defined(ENABLE_LZO)
    s->inputs.lzo_headroom = rand() % 2;
#endif
#if defined(ENABLE_FRAGMENT)
    s->inputs.fragment_headroom = (rand() % 2) * 4;
#endif
    s->inputs.headroom = (rand() % 10) * 4;
    s->inputs.overhead = (rand() % 10) * 4 + s->inputs.headroom;
    /* Make alignments multiple of 4, but throw in some weird ones half the time
     * to catch alignment calulations by mask instead of modulo.
     */
    s->inputs.alignment = (rand() % 5) * 4 + (rand() % 2);
}

void
show_inputs(struct inputs *inputs)
{
    msg (D_TEST_INFO, "Inputs: PMTU=%u (%s) TLS_AUTH_SIZE=%u PROTO=%s(%u-byte header) LINK_h/r=%u"

#if defined(ENABLE_LZO)
            " LZO_o/h=%u"
#endif
#if defined(ENABLE_FRAGMENT)
            " FRAG_o/h=%u"
#endif
            " CRYPTO: headroom=%u overhead=%u align=%u",

            inputs->PMTU,
            inputs->discovered_pmtu ? "discovered" : "default",

            inputs->TLS_AUTH_SIZE,
            proto_name_str(inputs->PROTO),
            my_proto_overhead[inputs->PROTO],
            inputs->link_headroom,
#if defined(ENABLE_LZO)
            inputs->lzo_headroom,
#endif
#if defined(ENABLE_FRAGMENT)
            inputs->fragment_headroom,
#endif
            inputs->headroom,
            inputs->overhead,
            inputs->alignment
            );
}

static int setup_fuzz(void **state) {
     *state  = calloc(1, sizeof(struct mystate));
     fuzzit(*state);
     return (*state == NULL);
}

static int setup_typical(void **state) {
     *state  = calloc(1, sizeof(struct mystate));
     struct mystate *s = *state;
     struct inputs inputs = {
        .discovered_pmtu    = false,
#if defined(LINK_MTU_STARTUP)
        .PMTU               = LINK_MTU_STARTUP,
#else
        .PMTU               = LINK_MTU_DEFAULT,
#endif
        .TLS_AUTH_SIZE      = 20,
        .PROTO              = 0,
        .link_headroom      = 0,
        .num_acks           = 1,
#if defined(ENABLE_LZO)
        .lzo_headroom       = 1,
#endif
#if defined(ENABLE_FRAGMENT)
        .fragment_headroom  = 4,
#endif
        .headroom           = 16,
        .overhead           = 16,
        .alignment          = 8,
     };
     s->inputs = inputs;
     return (*state == NULL);
}

static int teardown(void **state) {
  struct mystate *c = *state;

  free(c);
  return 0;
}

#if defined(IMPLEMENTATION_mtu2)
static void test_init(void **state)
{
  struct mystate *s = *state;

  show_inputs(&s->inputs);
  assert_true ( s->inputs.overhead >= s->inputs.headroom &&
         "The overhead includes headroom");


  my_expect_assert_failure (frame_get_data_headroom (&s->frame),
                            IS_INITIALIZED(&frame->config),
                            "data param getter _headroom() must throw if called before _init_config()");

  frame_init_config (&s->frame,
                    s->inputs.TLS_AUTH_SIZE,
                    s->inputs.link_headroom);

  my_expect_assert_failure (frame_get_data_headroom (&s->frame),
                            IS_INITIALIZED(&frame->config.crypto),
                            "data param getter _headroom() must throw if called before _init_crypto()");

  frame_init_crypto (&s->frame,
#if defined(ENABLE_LZO)
            s->inputs.lzo_headroom,
#endif
#if defined(ENABLE_FRAGMENT)
            s->inputs.fragment_headroom,
#endif
            s->inputs.headroom,
            s->inputs.overhead,
            s->inputs.alignment
    );

  assert_int_equal (frame_get_data_headroom (&s->frame),
                    s->inputs.link_headroom +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    s->inputs.headroom
                    );


  my_expect_assert_failure (frame_get_link_pmtu (&s->frame),
                            IS_INITIALIZED(&frame->link),
                            "link param getter _pmtu() must throw if called before _init_link()");

  frame_init_link (&s->frame,
                    s->inputs.PROTO);

  assert_true (frame_get_link_pmtu (&s->frame) == LINK_MTU_STARTUP);


#if defined(LINK_MSS)
  assert_int_equal (LINK_RECV_BUFSIZE_STARTUP(&s->frame), LINK_MSS + LINK_MSS_GUARD);
#else
  assert_int_equal (LINK_RECV_BUFSIZE_STARTUP(&s->frame), (IP_MAXPACKET - 28));
#endif

  assert_int_equal (TUN_RECV_BUFSIZE_STARTUP, TUN_MTU_DEFAULT + TUN_MSDU_GUARD);

}

static void test_link_encapsulations(void **state)
{
  struct mystate *s = *state;

  assert_true (frame_get_link_encapsulation (&s->frame) == my_proto_overhead[s->inputs.PROTO]);

  assert_true (frame_get_reliable_encapsulation (&s->frame, s->inputs.num_acks) ==
                    my_proto_overhead[s->inputs.PROTO] +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    ACK_SIZE(s->inputs.num_acks)
              );

  assert_true (frame_get_control_encapsulation (&s->frame, s->inputs.num_acks) ==
                    my_proto_overhead[s->inputs.PROTO] +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    ACK_SIZE(s->inputs.num_acks) +
                    s->inputs.TLS_AUTH_SIZE +
                    sizeof(packet_id_type)
              );
}

static void test_bufsize_calculations(void **state)
{
  struct mystate *s = *state;

  if (s->inputs.discovered_pmtu)
    {
        frame_set_mtu (&s->frame, s->inputs.PMTU);
        frame_print (&s->frame, D_MTU_INFO, "PMTU Updated:");

    }

  /* Socket send buffer */
  assert_int_equal (frame_get_link_bufsize (&s->frame),
                    s->inputs.PMTU -
                    my_proto_overhead[s->inputs.PROTO] +
                    s->inputs.link_headroom
                    );

  assert_int_equal (frame_get_control_payload_room (&s->frame, s->inputs.num_acks),
                    s->inputs.PMTU -
                    my_proto_overhead[s->inputs.PROTO] -
                    P_OPCODE_LEN -
                    SID_SIZE -
                    ACK_SIZE(s->inputs.num_acks) -
                    s->inputs.TLS_AUTH_SIZE -
                    sizeof(packet_id_type)
              );

  uint16_t payload_pre_padding =
                    s->inputs.PMTU -
                    my_proto_overhead[s->inputs.PROTO] -
                    P_OPCODE_LEN -
                    SID_SIZE -
                    s->inputs.overhead;

  msg (D_TEST_DEBUG, "payload_pre_padding %d bytes", payload_pre_padding);
  assert_true (payload_pre_padding > 0);
  uint16_t room;
  if (s->inputs.alignment > 0)
    {
      room = payload_pre_padding -  payload_pre_padding % s->inputs.alignment - 1;
      assert_true ( (payload_pre_padding <= s->inputs.alignment - 1 ||
                    room % s->inputs.alignment == s->inputs.alignment -1) &&
              "Max room occurs with minimum padding of 1 byte");
    }
  else
    {
      room = payload_pre_padding;
    }
#if defined(ENABLE_FRAGMENT)
    room -= s->inputs.fragment_headroom;

  assert_int_equal (frame_get_data_frag_payload_room (&s->frame), room);
#endif
    
#if defined(ENABLE_LZO)
    room -= s->inputs.lzo_headroom;
#endif

  msg (D_TEST_DEBUG, "Expected uncompressed data room: %d bytes. mtu.c expects %d", room, frame_get_data_comp_payload_room (&s->frame));
  assert_int_equal (frame_get_data_comp_payload_room (&s->frame), room);
  
  
}

static void test_headroom_calculations(void **state)
{
  struct mystate *s = *state;

  assert_int_equal (frame_get_control_headroom (&s->frame, s->inputs.num_acks),
                    s->inputs.link_headroom +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    ACK_SIZE(s->inputs.num_acks) +
                    s->inputs.TLS_AUTH_SIZE +
                    sizeof(packet_id_type)
              );

  assert_int_equal (frame_get_reliable_headroom (&s->frame, s->inputs.num_acks),
                    s->inputs.link_headroom +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    ACK_SIZE(s->inputs.num_acks)
              );

  /* Headroom needed for data compressed and fragmented buffers, in order to
   * encrypt them.
   */
  assert_int_equal (frame_get_data_headroom (&s->frame),
                    s->inputs.link_headroom +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    s->inputs.headroom
                    );

  /* Headroom needed for uncompressed data, in order to compress, fragment, and
   * encrypt.
   */
  assert_int_equal (frame_get_data_comp_headroom (&s->frame),
                    s->inputs.link_headroom +
                    P_OPCODE_LEN +
                    SID_SIZE +
#if defined(ENABLE_LZO)
                    s->inputs.lzo_headroom +
#endif
#if defined(ENABLE_FRAGMENT)
                    s->inputs.fragment_headroom +
#endif
                    s->inputs.headroom
                    );


#if defined(ENABLE_FRAGMENT)
  /* Headroom needed for compressed data, in order to fragment, and
   * encrypt.
   */
  assert_int_equal (frame_get_data_frag_headroom (&s->frame),
                    s->inputs.link_headroom +
                    P_OPCODE_LEN +
                    SID_SIZE +
                    s->inputs.fragment_headroom +
                    s->inputs.headroom
                    );
#endif
}

static void test_overhead_calculations(void **state)
{
  struct mystate *s = *state;

//  msg (D_TEST_INFO, "tun_buf_size=%d expected link_buf_size=%d actual link_buf_size=%d", tun_mtu, link_buf, LINK_RECV_BUFSIZE_STARTUP(&s->frame));
  
  uint16_t len;
  for (len = 1000 ; len < 1070 ; len++) {

    uint16_t fragmented;

    fragmented =  len +
#if defined(ENABLE_LZO)
            s->inputs.lzo_headroom +
#endif
#if defined(ENABLE_FRAGMENT)
            s->inputs.fragment_headroom +
#endif
            0;

    assert_int_equal (frame_get_data_padding(&s->frame, fragmented),
                      s->inputs.alignment ? 
                        (s->inputs.alignment - 
                          (fragmented + s->inputs.overhead - s->inputs.headroom) %s->inputs.alignment) : 
                        0);

    msg (D_TEST_DEBUG, "data=%u expect_data_overhead=%zu got=%u", len,
                        s->inputs.overhead +
                        frame_get_data_padding(&s->frame, fragmented) +
                        SID_SIZE +
                        P_OPCODE_LEN +
                        s->inputs.link_headroom,
                        frame_get_data_overhead (&s->frame, fragmented)
         );

    assert_int_equal (frame_get_data_overhead (&s->frame, fragmented),
                        s->inputs.overhead +
                        frame_get_data_padding(&s->frame, fragmented) +
                        SID_SIZE +
                        P_OPCODE_LEN +
                        s->inputs.link_headroom);

    msg (D_TEST_DEBUG, "data=%u expect_data_comp_overhead=%zu got=%u", len,
                        fragmented - len + /* compression + fragmentation */
                        s->inputs.overhead +
                        frame_get_data_padding(&s->frame, fragmented) +
                        SID_SIZE +
                        P_OPCODE_LEN +
                        s->inputs.link_headroom,
                        frame_get_data_comp_overhead (&s->frame, len)
         );

    assert_int_equal (frame_get_data_comp_overhead (&s->frame, len),
                        fragmented - len + /* compression + fragmentation */
                        s->inputs.overhead +
                        frame_get_data_padding(&s->frame, fragmented) +
                        SID_SIZE +
                        P_OPCODE_LEN +
                        s->inputs.link_headroom);
    }

}
#endif


unsigned int verb = 0;

/* Convenience breakpoint variable. Set a conditional breakpoint on any line
 * in your debugger, on the condition that bp=={number}
 * In verbose mode, messages print the value of bp at the time they were called.
 * you can increment or change it anywhere state changes, and if you notice
 * something amiss, place a breakpoint at that state value. It's useful for
 * debugging the tests, stopping just before a section that is interesting to
 * step through.
 *
 * You can also place a breakpoint on the cmocka function _fail to stop as soon
 * as an assertion fails.
 */
unsigned int bp = 0;

static void
do_getopt (int argc, char **argv)
{
  int c;
  while (1)
    {
      int option_index = 0;
      static struct option long_options[] = {
        {"verb", optional_argument, 0, 'v'},
        {0, 0, 0, 0}
      };

      c = getopt_long (argc, argv, "v::",
                       long_options, &option_index);
      if (c == -1)
        break;

      switch (c)
        {

        case 'v': if (optarg)
            verb = atoi (optarg);
          else
            verb++;
          break;
        case '?':
          exit (1);
          break;

        default:
          printf ("?? getopt returned character code 0%o ??\n", c);
        }
    }
}

int main(int argc, char **argv) {
    const struct CMUnitTest tests[] = {
#if defined(IMPLEMENTATION_mtu2)
        cmocka_unit_test(test_init),
        cmocka_unit_test(test_link_encapsulations),
        cmocka_unit_test(test_bufsize_calculations),
        cmocka_unit_test(test_headroom_calculations),
        cmocka_unit_test(test_overhead_calculations),
#endif
    };

    int result = 0, i;

    do_getopt (argc, argv);

    if (sizeof(tests) != 0)
      {
        srand(0);
        result = cmocka_run_group_tests_name("test_typical_inputs", tests, setup_typical, teardown);
        for (i = 0; i < 10000 && result == 0; i++)
          {
            result = cmocka_run_group_tests_name("test_fuzz_inputs", tests, setup_fuzz, teardown);
          }
      }
    else
      return AUTOMAKE_TEST_SKIPPED;

    if (result == 255) /* Cmocka error, failed to test */
      return AUTOMAKE_TEST_HARD_ERROR;

    /* 0 = pass, 1 = fail */
    return !!result;
}
