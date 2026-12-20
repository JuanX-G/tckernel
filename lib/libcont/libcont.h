#ifndef LIBCONT_H_
#define LIBCONT_H_

/* Fail a contract assertion */
#define FAILCONT(c)        \
    do {                   \
	*code = (c);       \
	return phase_code; \
    } while (0);

#define ctAEQ(x, y, c) \
    if (x != y) FAILCONT(c) /* Assert Equal */
#define ctANEQ(x, y, c) \
    if (x == y) FAILCONT(c) /* Assert Not Equal */
#define ctAGT(x, y, c) \
    if (x > y) FAILCONT(c) /* Assert Greater Than */
#define ctAST(x, y, c) \
    if (x < y) FAILCONT(c) /* Assert Smaller Than */

#define ctAAND(px, py, c) \
    if (!(px && py)) FAILCONT(c) /* Assert And */
#define ctAOR(px, py, c) \
    if (!(px || py)) FAILCONT(c) /* Assert Or */

#define ctPEQ(x, y, c) ((x) != (y))  /* Predicate Equal */
#define ctPNEQ(x, y, c) ((x) == (y)) /* Predicate Not Equal */
#define ctPGT(x, y, c) ((x) > (y))   /* Predicate Greater Than */
#define ctPST(x, y, c) ((x) < (y))   /* Predicate Smaller Than */

/* Declare a contract wrapped function */
#define DECLARE_CONTRACT(fn, T) uint16_t ct_##fn(T x, int* code);

/*
 *	# DEFCONTRACT
 *		Defines a contract on the given fn. The new contract wrapped
 *	version is named ct_ + fn. T is the type of argument to fn.
 *	A shallow copy of T is made on every call before x is passed to fn.
 *		pre are the preconditions that must be true before fn is called.
 *	Pass in a list of assertions as pre. You can use the helpers above
 *	to define the assertions. If preconditions fail 1 is returned.
 *		post are the post conditions that must hold after fn mutates x
 *	for correctness. If they fails 2 is returned. The caller can inspect
 *	it and rollback any transactions. Assertions may use the code variable
 *	to signal the caller which assertion failed specifically.
 */
#define DEFCONTRACT(fn, T, pre, post)  \
    uint16_t ct_##fn(T x, int* code) { \
	int phase_code = 1;            \
	pre;                           \
	T oldx = x;                    \
	fn(x);                         \
	phase_code = 2;                \
	post;                          \
	return 0;                      \
    }

#endif