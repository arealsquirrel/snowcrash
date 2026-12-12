#ifndef SC_ALLOCATOR_H
#define SC_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>

enum SlabFlags {
	SLAB_FLAG_PARTIAL = 0,
	SLAB_FLAG_FULL = 1,
	SLAB_FLAG_FREE = 2
};

struct SlabAllocator {
	struct Slab *partial_list;
	struct Slab *full_list;
	struct Slab *empty_list;

	uint16_t object_size;
	uint8_t  objects_per_slab;

	uint16_t active_objects;
	uint16_t slab_count;
	uint16_t sys_page_size;
};

struct SlabAllocatorHeader {
	struct Slab *slab;
	struct SlabAllocatorHeader *next;
};

struct Slab {
	struct Slab *back;
	struct Slab *next;
	uint8_t allocated_count;

	/*
	 * we are using a modified free list, where we allocate new blocks
	 * and headers when the free list runs out so we don't have the upfront
	 * O(n) operation of allocating all the headers
	 */
	struct SlabAllocatorHeader *free_list;

	uint8_t flags;
	uintptr_t *memory;
};

/**
 * creates a new slab allocator
 * 	object_size = the size of the object we are slabing
 */
void scCreateSlabAllocator(
		struct SlabAllocator *alloc, size_t object_size);

/**
 * creates a new slab empty on the slab allocator
 */
struct Slab *scSlabAllocatorNewSlab(
		struct SlabAllocator *alloc);

/**
 * destroys a slab on the slab allocator
 */
void scSlabAllocatorDestroySlab(
		struct SlabAllocator *alloc, struct Slab *slab);

/**
 * uses the memory adress of an allocation to find
 * the given slab it uses
 */
struct Slab *scSlabAllocatorGetSlab(
		struct SlabAllocator *alloc, void *mem);

/**
 * allocates memory to a slab
 */
void *scSlabAllocatorAllocate(
		struct SlabAllocator *alloc);

/**
 * allocates a block on a particular slab
 */
void *scSlabAllocatorAllocateOnSlab(
		struct SlabAllocator *alloc, struct Slab *slab);

/**
 * frees a block on a particular slab
 */
void scSlabAllocatorFreeOnSlab(
		struct SlabAllocator *alloc, struct Slab *slab, void *mem);

/**
 * frees memory on the slab
 */
void scSlabAllocatorFree(
		struct SlabAllocator *alloc, void* mem);

void scDestroySlabAllocator(struct SlabAllocator *alloc);

void scAllocatorToString(struct SlabAllocator *alloc, size_t buf_size, char *str);

#endif
