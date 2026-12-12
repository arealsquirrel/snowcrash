#ifndef SC_INSTANCE_H
#define SC_INSTANCE_H

/*
 * a cache of allocators the engine uses
 */
struct ScAllocatorCache {

};

struct ScInstance {
    struct ScAllocatorCache allocator_cache;
};

#endif
