#ifndef SC_ALLOCATOR_H
#define SC_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>

enum ScSlabFlags {
	SLAB_FLAG_PARTIAL = 0,
	SLAB_FLAG_FULL = 1,
	SLAB_FLAG_FREE = 2
};

struct ScSlabAllocator {
	struct ScSlab *partial_list;
	struct ScSlab *full_list;
	struct ScSlab *empty_list;

	uint16_t object_size;
	uint8_t  objects_per_slab;

	uint16_t active_objects;
	uint16_t slab_count;
	uint16_t sys_page_size;
};

struct ScSlabAllocatorHeader {
	struct ScSlab *slab;
	struct ScSlabAllocatorHeader *next;
};

struct ScSlab {
	struct ScSlab *back;
	struct ScSlab *next;
	uint8_t allocated_count;

	/*
	 * we are using a modified free list, where we allocate new blocks
	 * and headers when the free list runs out so we don't have the upfront
	 * O(n) operation of allocating all the headers
	 */
	struct ScSlabAllocatorHeader *free_list;

	uint8_t flags;
	uintptr_t *memory;
};

/**
 * creates a new slab allocator
 * 	object_size = the size of the object we are slabing
 */
void scCreateSlabAllocator(
		struct ScSlabAllocator *alloc, size_t object_size);

/**
 * creates a new slab empty on the slab allocator
 */
struct ScSlab *scSlabAllocatorNewSlab(
		struct ScSlabAllocator *alloc);

/**
 * destroys a slab on the slab allocator
 */
void scSlabAllocatorDestroySlab(
		struct ScSlabAllocator *alloc, struct ScSlab *slab);

/**
 * uses the memory adress of an allocation to find
 * the given slab it uses
 */
struct ScSlab *scSlabAllocatorGetSlab(
		struct ScSlabAllocator *alloc, void *mem);

/**
 * allocates memory to a slab
 */
void *scSlabAllocatorAllocate(
		struct ScSlabAllocator *alloc);

/**
 * allocates a block on a particular slab
 */
void *scSlabAllocatorAllocateOnSlab(
		struct ScSlabAllocator *alloc, struct ScSlab *slab);

/**
 * frees a block on a particular slab
 */
void scSlabAllocatorFreeOnSlab(
		struct ScSlabAllocator *alloc, struct ScSlab *slab, void *mem);

/**
 * frees memory on the slab
 */
void scSlabAllocatorFree(
		struct ScSlabAllocator *alloc, void* mem);

void scDestroySlabAllocator(struct ScSlabAllocator *alloc);

void scAllocatorToString(struct ScSlabAllocator *alloc, size_t buf_size, char *str);

#endif
