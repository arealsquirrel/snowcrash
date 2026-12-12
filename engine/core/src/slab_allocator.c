
#include <snowcrash/slab_allocator.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <unistd.h>

void scCreateSlabAllocator(
		struct ScSlabAllocator *alloc, size_t object_size) {

	alloc->object_size = object_size;
	alloc->sys_page_size = sysconf(_SC_PAGESIZE);
	alloc->objects_per_slab = (alloc->sys_page_size - sizeof(struct ScSlab)) / (sizeof(struct ScSlabAllocatorHeader) + object_size);	
	alloc->active_objects = 0;
	alloc->partial_list = NULL;
	alloc->full_list = NULL;
	alloc->empty_list = NULL;
}

struct ScSlab *scSlabAllocatorNewSlab(
		struct ScSlabAllocator *alloc) {

	char *mem = malloc(alloc->sys_page_size);
	
	struct ScSlab *slab = (struct ScSlab*)mem; // malloc(sizeof(struct ScSlab));
	slab->allocated_count = 0;
	slab->flags = SLAB_FLAG_FREE;
	slab->memory = (uintptr_t*)((uintptr_t)mem + sizeof(struct ScSlab)); 
	slab->free_list = NULL; //(struct ScSlabAllocatorHeader*)slab->memory;

	// this is an o(n) operation
	for(size_t i = 0; i < alloc->objects_per_slab; i++) {
		struct ScSlabAllocatorHeader *header = (struct ScSlabAllocatorHeader*)((uintptr_t)slab->memory + (i * alloc->object_size));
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

void scSlabAllocatorDestroySlab(struct ScSlabAllocator *alloc, struct ScSlab *slab) {
	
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
		struct ScSlabAllocator *alloc, struct ScSlab *slab) {
	
	if(slab->flags == SLAB_FLAG_FULL) { 
		return NULL;
	}

	// we doing page allocator under the hood now
	struct ScSlabAllocatorHeader *header = slab->free_list;
	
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
	return (void*)((uintptr_t)header + sizeof(struct ScSlabAllocatorHeader)); 
}

struct ScSlab *scSlabAllocatorGetSlab(struct ScSlabAllocator *alloc, void *mem) {
	struct ScSlabAllocatorHeader *header = (struct ScSlabAllocatorHeader*)((uintptr_t)mem - sizeof(struct ScSlabAllocatorHeader));
	return (struct ScSlab*)header->slab;
}

void *scSlabAllocatorAllocate(struct ScSlabAllocator *alloc) {
	if(alloc->empty_list != NULL) {
		return scSlabAllocatorAllocateOnSlab(alloc, alloc->empty_list);
	}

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

void scDestroySlabAllocator(struct ScSlabAllocator *alloc) {
	while(alloc->empty_list != NULL) {
		struct ScSlab *s = alloc->empty_list;
		alloc->empty_list = s->back;
		free(s);
	}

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

