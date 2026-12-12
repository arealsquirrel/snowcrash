
#include <snowcrash/allocator.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <unistd.h>

void scCreateSlabAllocator(
		struct SlabAllocator *alloc, size_t object_size) {

	alloc->object_size = object_size;
	alloc->sys_page_size = sysconf(_SC_PAGESIZE);
	alloc->objects_per_slab = (alloc->sys_page_size - sizeof(struct Slab)) / (sizeof(struct SlabAllocatorHeader) + object_size);	
	alloc->active_objects = 0;
	alloc->partial_list = NULL;
	alloc->full_list = NULL;
	alloc->empty_list = NULL;
}

struct Slab *scSlabAllocatorNewSlab(
		struct SlabAllocator *alloc) {

	char *mem = malloc(alloc->sys_page_size);
	
	struct Slab *slab = (struct Slab*)mem; // malloc(sizeof(struct Slab));
	slab->allocated_count = 0;
	slab->flags = SLAB_FLAG_FREE;
	slab->memory = (uintptr_t*)((uintptr_t)mem + sizeof(struct Slab)); 
	slab->free_list = NULL; //(struct SlabAllocatorHeader*)slab->memory;

	// this is an o(n) operation
	for(size_t i = 0; i < alloc->objects_per_slab; i++) {
		struct SlabAllocatorHeader *header = (struct SlabAllocatorHeader*)((uintptr_t)slab->memory + (i * alloc->object_size));
		header->slab = slab;
		header->next = slab->free_list;
		slab->free_list = header;
	}
	
	// place it in the empty list
	if(alloc->empty_list) alloc->empty_list->next = slab;
	slab->back = alloc->empty_list;
	alloc->empty_list = slab;
	slab->next = NULL;

	alloc->slab_count++;

	return slab;
}

void scSlabAllocatorDestroySlab(struct SlabAllocator *alloc, struct Slab *slab) {
	
	// remove it from whatever list its in and add it to the empty list
	if(slab->back) slab->back->next = slab->next;
	if(slab->next) slab->next->back = slab->back;

	// add it to the empty list
	if(alloc->empty_list) alloc->empty_list->next = slab;
	slab->back = alloc->empty_list;
	alloc->empty_list = slab;

	free(slab);
}

void *scSlabAllocatorAllocateOnSlab(
		struct SlabAllocator *alloc, struct Slab *slab) {
	
	if(slab->flags == SLAB_FLAG_FULL) { 
		return NULL;
	}

	// we doing page allocator under the hood now
	struct SlabAllocatorHeader *header = slab->free_list;
	
	if(header == NULL) {
		printf("no free memory on slab\n");
		return NULL;
	}

	slab->free_list = slab->free_list->next;

	if(header->next == NULL) {
		slab->flags = SLAB_FLAG_FULL;

		if(slab->back) slab->back->next = slab->next;
		if(slab->next) slab->next->back = slab->back;
		if(slab->next == NULL && slab->back == NULL) alloc->partial_list = NULL;
		if(alloc->full_list) alloc->full_list->next = slab;

		slab->back = alloc->full_list;
		alloc->full_list = slab;
		slab->next = NULL;
	}

	if(slab->allocated_count == 0) {
		slab->flags = SLAB_FLAG_PARTIAL;
	
		if(slab->back) slab->back->next = slab->next;
		if(slab->next) slab->next->back = slab->back;
		if(slab->next == NULL && slab->back == NULL) alloc->empty_list = NULL;
		if(alloc->partial_list) alloc->partial_list->next = slab;

		slab->back = alloc->partial_list;
		alloc->partial_list = slab;
		slab->next = NULL;
	}

	slab->allocated_count++;
	return (void*)((uintptr_t)header + sizeof(struct SlabAllocatorHeader)); 

	slab->flags = SLAB_FLAG_FULL;
	printf("no block!");
	return NULL;
}

struct Slab *scSlabAllocatorGetSlab(struct SlabAllocator *alloc, void *mem) {
	struct SlabAllocatorHeader *header = (struct SlabAllocatorHeader*)((uintptr_t)mem - sizeof(struct SlabAllocatorHeader));
	return (struct Slab*)header->slab;
}

void *scSlabAllocatorAllocate(struct SlabAllocator *alloc) {
	if(alloc->empty_list != NULL) {
		return scSlabAllocatorAllocateOnSlab(alloc, alloc->empty_list);
	}

	if(alloc->partial_list != NULL) {
		return scSlabAllocatorAllocateOnSlab(alloc, alloc->partial_list);
	}

	struct Slab *slab = scSlabAllocatorNewSlab(alloc);
	return scSlabAllocatorAllocateOnSlab(alloc, slab);
}

void scSlabAllocatorFree(struct SlabAllocator *alloc, void* mem) {

	struct Slab *slab = scSlabAllocatorGetSlab(alloc, mem);
	struct SlabAllocatorHeader *header = (struct SlabAllocatorHeader*)((uintptr_t)mem - sizeof(struct SlabAllocatorHeader));

	header->next = slab->free_list;
	slab->free_list = header;

	slab->allocated_count--;

	if(slab->allocated_count == 0) {
		slab->flags = SLAB_FLAG_FREE;
		if(slab->back) slab->back->next = slab->next;
		if(slab->next) slab->next->back = slab->back;
		if(slab->next == NULL && slab->back == NULL) alloc->partial_list = NULL;
		if(alloc->empty_list) alloc->empty_list->next = slab;
		slab->back = alloc->empty_list;
		alloc->empty_list = slab;
		slab->next = NULL;
	}

	if(slab->flags == SLAB_FLAG_FULL) {
		slab->flags = SLAB_FLAG_PARTIAL;
		if(slab->back) slab->back->next = slab->next;
		if(slab->next) slab->next->back = slab->back;
		if(slab->next == NULL && slab->back == NULL) alloc->full_list = NULL;
		if(alloc->partial_list) alloc->partial_list->next = slab;
		slab->back = alloc->partial_list;
		alloc->partial_list = slab;
		slab->next = NULL;
	}
}

void scDestroySlabAllocator(struct SlabAllocator *alloc) {
	while(alloc->empty_list != NULL) {
		struct Slab *s = alloc->empty_list;
		alloc->empty_list = s->back;
		free(s);
	}

	while(alloc->partial_list != NULL) {
		struct Slab *s = alloc->partial_list;
		alloc->partial_list = s->back;
		free(s);
	}

	while(alloc->full_list != NULL) {
		struct Slab *s = alloc->full_list;
		alloc->full_list = s->back;
		free(s);
	}
}

void scAllocatorToString(struct SlabAllocator *alloc, size_t buf_size, char *str) {
	snprintf(str, buf_size, 
			"[active objects: %i, slabs: %i, obj size: %i, obj p slab: %u]", 
			alloc->active_objects, alloc->slab_count, alloc->object_size, alloc->objects_per_slab);
}

