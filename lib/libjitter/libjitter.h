#ifndef LIBJITTER_H_
#define LIBJITTER_H_

#include <stdint.h>

inline uint64_t xors_rand_gen(uint8_t base);
inline uint64_t xors_rand(uint64_t* state);
inline uint64_t jitter_range(uint64_t, uint64_t, uint64_t);

#endif
