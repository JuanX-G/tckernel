# The TransaCtion KERNEL

            _A small kernel for handling futures contracts at scale._

The kernel provides its own implementations of the basic libraries to keep
the code auditable and controled, the library code can be found in '/lib'.
Example libraries include:

- libarr --- Arrays
- libbit --- Bitarrays
- libbread --- Arenas
- libcont --- For wrapping sensitive functions in explicit pre- and
  post-conditions
- libdbpool --- A DB connection pool for PostgreSQL
- libdb --- A db query exector, built on top of the libdbpool
- libjitter --- A library for quickly generating basic randomness for network
  back-off jitters
- libquery --- A wrapper library for safe, preloaded SQL queries
- libshmrb --- A library for working with a shared memory ringbuffer for IPC.
- libsok --- A library for streaming data over unix sockets.
- libstr --- A library for working with strings.
