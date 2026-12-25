#ifndef LIBQUE_H_
#define LIBQUE_H_
#include "defs.h"
#include "i_libque.h"

/*
 * # Queue Types Registry
 * # Syntax
 *		- Static queues: X_STATIC(queueName, elementType, capacity)
 *      - Dynamic queues: X_DYNAMIC(queueName, elementType)
 */
#define QUEUE_REGISTRY(X_STATIC, X_DYNAMIC) \
	X_STATIC(IntStaticQ, int, 1024)         \
	X_STATIC(ByteStaticQ, uint8_t, 4096)    \
	X_DYNAMIC(DoubleDynQ, double)           \
	X_DYNAMIC(PtrDynQ, void*)               \
	X_STATIC(StaticSokPacketQ, SokPacket, 512)

#define GEN_STATIC_DEF(Name, T, CAP) DEFINE_STATIC_QUEUE(Name, T, CAP)
#define GEN_DYNAMIC_DEF(Name, T) DEFINE_DYNAMIC_QUEUE(Name, T)

QUEUE_REGISTRY(GEN_STATIC_DEF, GEN_DYNAMIC_DEF)

#undef GEN_STATIC_DEF
#undef GEN_DYNAMIC_DEF

/* Helper macros to format "_Generic" branches */
#define MUT_BRANCH_STATIC(Name, T, CAP) Name* : Name##_push,
#define MUT_BRANCH_DYNAMIC(Name, T) Name* : Name##_push,

#define POP_BRANCH_STATIC(Name, T, CAP) Name* : Name##_pop,
#define POP_BRANCH_DYNAMIC(Name, T) Name* : Name##_pop,

#define FREE_BRANCH_STATIC(Name, T, CAP) Name* : Name##_init, /* No-op reset */
#define FREE_BRANCH_DYNAMIC(Name, T) Name* : Name##_free,

#define LEN_BRANCH_STATIC(Name, T, CAP) \
	Name* : Name##_len,                 \
	        const Name* : Name##_len,

#define LEN_BRANCH_DYNAMIC(Name, T) \
	Name* : Name##_len,             \
	        const Name* : Name##_len,

#define EMPTY_BRANCH_STATIC(Name, T, CAP) \
	Name* : Name##_is_empty,              \
	        const Name* : Name##_is_empty,

#define EMPTY_BRANCH_DYNAMIC(Name, T) \
	Name* : Name##_is_empty,          \
	        const Name* : Name##_is_empty,

typedef struct {
	char _unused;
} _q_generic_sentinel_t;
static inline void _q_invalid_type(void) {}

#define q_push(q, val) _Generic((q),                      \
    QUEUE_REGISTRY(MUT_BRANCH_STATIC, MUT_BRANCH_DYNAMIC) \
        _q_generic_sentinel_t*: _q_invalid_type)((q), (val))

#define q_pop(q, out_ptr) _Generic((q),                   \
    QUEUE_REGISTRY(POP_BRANCH_STATIC, POP_BRANCH_DYNAMIC) \
        _q_generic_sentinel_t*: _q_invalid_type)((q), (out_ptr))

#define q_len(q) _Generic((q),                            \
    QUEUE_REGISTRY(LEN_BRANCH_STATIC, LEN_BRANCH_DYNAMIC) \
        _q_generic_sentinel_t*: _q_invalid_type)(q)

#define q_is_empty(q) _Generic((q),                           \
    QUEUE_REGISTRY(EMPTY_BRANCH_STATIC, EMPTY_BRANCH_DYNAMIC) \
        _q_generic_sentinel_t*: _q_invalid_type)(q)

#define q_free(q) _Generic((q),                             \
    QUEUE_REGISTRY(FREE_BRANCH_STATIC, FREE_BRANCH_DYNAMIC) \
        _q_generic_sentinel_t*: _q_invalid_type)(q)
#endif