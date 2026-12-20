#include <stdint.h>
#include <time.h>

#define BASE_RAND_GENV 69

inline uint64_t xors_rand_gen(uint8_t base) {
    time_t tm;
    time(&tm);
    return (base + 1) * ((((uint64_t)&tm) >> 8) + 1) * (uint64_t)tm;
}

static inline uint64_t xors_rand(uint64_t* state) {
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return *state = x;
}

static inline uint64_t jitter_range(uint64_t val, uint64_t lower,
				    uint64_t upper) {
    uint64_t range =
	upper - lower;  // use (upper - lower + 1) for inclusive [lower, upper]
    return lower + (uint64_t)(((__uint128_t)val * range) >> 64);
}
