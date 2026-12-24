#ifndef SC_INSTANCE_H
#define SC_INSTANCE_H

#include "snowcrash/slab_allocator.h"

/*
 * a cache of allocators the engine uses
 */
struct ScAllocatorCache {
    struct ScSlabAllocator byte_32;
    struct ScSlabAllocator byte_64;
    struct ScSlabAllocator byte_128;
};

struct ScInstance {
    struct ScAllocatorCache allocator_cache;
};

#endif
