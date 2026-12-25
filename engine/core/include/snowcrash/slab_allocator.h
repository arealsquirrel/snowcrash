#ifndef SC_ALLOCATOR_H
#define SC_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>

#define SC_SLAB_ALLOC_PAGE_SIZE 1024*16

/**
 * @brief A slab allocator is a memory management mechanism that allocates memory in fixed-size blocks called slabs.
 * It is designed to efficiently manage memory for objects of the same size, reducing fragmentation and improving allocation speed.
 * The slab allocator maintains a list of slabs, each containing multiple objects, and provides functions for creating, 
 * allocating, freeing, and destroying slabs and objects.
 */
struct ScSlabAllocator {
	struct ScSlab *partial_list;
	struct ScSlab *full_list;

	uint16_t object_size;
	uint8_t  objects_per_slab;

	uint16_t active_objects;
	uint16_t slab_count;
};

/**
 * @brief This is the header for each slab in the structure. 
 * it maintains a pointer to the next free object.
 */
struct ScSlabAllocatorHeader {
	struct ScSlabAllocatorHeader *next;
};

/**
 * @brief defines a slab with references to the next and previous slabs, a count of allocated objects, a pointer to the free list of objects.
 */
struct ScSlab {
	struct ScSlab *back;
	struct ScSlab *next;
	uint8_t allocated_count;

	struct ScSlabAllocatorHeader *free_list;
	size_t bump;

	uintptr_t *memory;
};

/**
 * @brief a new slab allocator
 * @param object_size = the size of the object we are slabing
 */
void scCreateSlabAllocator(
		struct ScSlabAllocator *alloc, size_t object_size);

/**
 * @brief creates a new slab empty on the slab allocator
 */
struct ScSlab *scSlabAllocatorNewSlab(
		struct ScSlabAllocator *alloc);

/**
 * @brief destroys a slab on the slab allocator
 */
void scSlabAllocatorDestroySlab(
		struct ScSlabAllocator *alloc, struct ScSlab *slab);

/**
 * @brief uses the memory adress of an allocation to find
 * the given slab it uses
 */
struct ScSlab *scSlabAllocatorGetSlab(void *mem);

/**
 * @brief allocates memory to a slab
 */
void *scSlabAllocatorAllocate(
		struct ScSlabAllocator *alloc);

/**
 * @brief allocates a block on a particular slab
 */
void *scSlabAllocatorAllocateOnSlab(
		struct ScSlabAllocator *alloc, struct ScSlab *slab);

void scSlabAllocatorAllocateBatch(
		struct ScSlabAllocator *alloc, void **objects, size_t count);

/**
 * @brief frees memory on the slab
 */
void scSlabAllocatorFree(
		struct ScSlabAllocator *alloc, void* mem);

void scDestroySlabAllocator(struct ScSlabAllocator *alloc);

void scAllocatorToString(struct ScSlabAllocator *alloc, size_t buf_size, char *str);

#endif
