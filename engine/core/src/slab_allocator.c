
#include <snowcrash/slab_allocator.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <unistd.h>

// aligns all our slabs to 16 bytes
#define SLAB_ALIGN ((size_t)16)
#define ALIGN_UP(n) (((n) + SLAB_ALIGN - 1) & ~(SLAB_ALIGN - 1))

/*
 * pushes a slab onto a linked list of slabs
 */
inline static void push(struct ScSlab **head, struct ScSlab *s) {
    s->back = NULL;
    s->next = *head;
    if (*head) (*head)->back = s;
    *head = s;
}

/*
 * removes a slab from a linked list of slabs
 */
inline static void unlink_slab(struct ScSlab **head, struct ScSlab *s) {
    if (s->back) s->back->next = s->next;
    else *head = s->next;
    if (s->next) s->next->back = s->back;
}

void scCreateSlabAllocator(
		struct ScSlabAllocator *alloc, size_t object_size) {

	alloc->object_size = ALIGN_UP(object_size); 
	alloc->objects_per_slab = (SC_SLAB_ALLOC_PAGE_SIZE - ALIGN_UP(sizeof(struct ScSlab))) / alloc->object_size;	
	alloc->active_objects = 0;
	alloc->slab_count = 0;
	alloc->partial_list = NULL;
	alloc->full_list = NULL;
}

struct ScSlab *scSlabAllocatorNewSlab(
		struct ScSlabAllocator *alloc) {

	char *mem = aligned_alloc(SC_SLAB_ALLOC_PAGE_SIZE, SC_SLAB_ALLOC_PAGE_SIZE);
	
	struct ScSlab *slab = (struct ScSlab*)mem;
	slab->allocated_count = 0;
	slab->flags = SLAB_FLAG_PARTIAL;
	slab->memory = (uintptr_t*)((uintptr_t)mem + ALIGN_UP(sizeof(struct ScSlab))); 
	slab->free_list = NULL; //(struct ScSlabAllocatorHeader*)((char *)slab + ALIGN_UP(sizeof(struct ScSlab)));

	// this is an o(n) operation
	for(size_t i = 0; i < alloc->objects_per_slab; i++) {
		struct ScSlabAllocatorHeader *header = (struct ScSlabAllocatorHeader*)((uintptr_t)slab->memory + (i * alloc->object_size + sizeof(struct ScSlabAllocatorHeader)));
		header->slab = slab;
		header->next = slab->free_list;
		slab->free_list = header;
	}

	
	// place it in the empty list
	push(&alloc->partial_list, slab);

	alloc->slab_count++;

	return slab;
}

void scSlabAllocatorDestroySlab(struct ScSlabAllocator *alloc, struct ScSlab *slab) {
	
	// remove it from whatever list its in and add it to the empty list
	if(slab->back) slab->back->next = slab->next;
	if(slab->next) slab->next->back = slab->back;

	free(slab);
}

void *scSlabAllocatorAllocateOnSlab(
		struct ScSlabAllocator *alloc, struct ScSlab *slab) {
	
	if(slab->flags == SLAB_FLAG_FULL)
		return NULL;

	struct ScSlabAllocatorHeader *header = slab->free_list;
	
	if(header == NULL) {
		printf("no free memory on slab\n");
		return NULL;
	}

	slab->free_list = slab->free_list->next;

	if(header->next == NULL) {
		slab->flags = SLAB_FLAG_FULL;

		unlink_slab(&alloc->partial_list, slab);
		push(&alloc->full_list, slab);
	}

	slab->allocated_count++;
	alloc->active_objects++;
	return (void*)((uintptr_t)header + sizeof(struct ScSlabAllocatorHeader)); 
}

struct ScSlab *scSlabAllocatorGetSlab(struct ScSlabAllocator *alloc, void *mem) {
	struct ScSlab *s = (struct ScSlab *)((uintptr_t)mem & ~(uintptr_t)(SC_SLAB_ALLOC_PAGE_SIZE - 1));
	return s;
}

void *scSlabAllocatorAllocate(struct ScSlabAllocator *alloc) {
	if(alloc->partial_list != NULL) {
		return scSlabAllocatorAllocateOnSlab(alloc, alloc->partial_list);
	}

	struct ScSlab *slab = scSlabAllocatorNewSlab(alloc);
	return scSlabAllocatorAllocateOnSlab(alloc, slab);
}

void scSlabAllocatorFree(struct ScSlabAllocator *alloc, void* mem) {
	struct ScSlab *slab = scSlabAllocatorGetSlab(alloc, mem);
	struct ScSlabAllocatorHeader *header = (struct ScSlabAllocatorHeader*)((uintptr_t)mem - sizeof(struct ScSlabAllocatorHeader));

	header->next = slab->free_list;
	slab->free_list = header;

	slab->allocated_count--;
	alloc->active_objects--;

	if(slab->flags == SLAB_FLAG_FULL) {
		slab->flags = SLAB_FLAG_PARTIAL;

		unlink_slab(&alloc->full_list, slab);
		push(&alloc->partial_list, slab);
	}
}

void scDestroySlabAllocator(struct ScSlabAllocator *alloc) {
	while(alloc->partial_list != NULL) {
		struct ScSlab *s = alloc->partial_list;
		alloc->partial_list = s->back;
		free(s);
	}

	while(alloc->full_list != NULL) {
		struct ScSlab *s = alloc->full_list;
		alloc->full_list = s->back;
		free(s);
	}
}

void scAllocatorToString(struct ScSlabAllocator *alloc, size_t buf_size, char *str) {
	snprintf(str, buf_size, 
			"[active objects: %i, slabs: %i, obj size: %i, obj p slab: %u]", 
			alloc->active_objects, alloc->slab_count, alloc->object_size, alloc->objects_per_slab);
}

