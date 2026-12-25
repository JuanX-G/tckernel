#include <stdint.h>

inline void bit_set(uint32_t* arr, uint32_t k) {
	arr[k >> 5] |= (1U << (k & 31));
}

inline void bit_clear(uint32_t* arr, uint32_t k) {
	arr[k >> 5] &= ~(1U << (k & 31));
}

inline uint32_t bit_get(const uint32_t* arr, uint32_t k) {
	return (arr[k >> 5] >> (k & 31)) & 1U;
}
