#ifndef SC_ALLOCATOR_H
#define SC_ALLOCATOR_H

#include <cstddef>

typedef void *(*scAllocatorAllocateFN)(void *alloc, size_t size);
typedef void (*scAllocatorBatchAllocateFn)(void *alloc, void **objects, size_t alloc_size, size_t object_size);
typedef void (*scAllocatorFreeFN)(void *alloc, void *mem);

/**
 * @brief an abstact field for an allocator structure.
 */
typedef struct {
    scAllocatorAllocateFN alloc_fn;
    scAllocatorBatchAllocateFn batch_allocate_fn;
    scAllocatorFreeFN free_fn;

    void *alloc;
} ScAllocator;

/**
 * @brief uses the functions inside the ScAllocator struct to call the allocate function with some safety checks.
 * 
 * @param alloc the allocator
 * @param size the size of the memory block you want
 */
void scAllocatorAlloc(ScAllocator *alloc, size_t size);

/**
 * @brief calls the free function inside of ScAllocator
 * 
 * @param alloc the allocator 
 * @param mem pointer the memory you want to free
 */
void scAllocatorFree(ScAllocator *alloc, void *mem);

/**
 * @brief 
 * 
 * @param alloc 
 * @param objects 
 * @param alloc_size 
 * @param object_count 
 */
void scAllocatorBatchAlloc(ScAllocator *alloc, void **objects, size_t alloc_size, size_t object_count);

#endif