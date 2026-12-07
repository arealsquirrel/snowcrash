
#include <snowcrash/allocator.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void scCreateSlabAllocator(
		struct SlabAllocator *alloc, size_t object_size) {

	alloc->object_size = object_size;
	alloc->objects_per_slab = 32;
	
	alloc->active_objects = 0;

	alloc->partial_list = NULL;
	alloc->full_list = NULL;
	alloc->empty_list = NULL;
}

struct Slab *scSlabAllocatorNewSlab(
		struct SlabAllocator *alloc) {
	
	struct Slab *slab = malloc(sizeof(struct Slab));
	slab->available_bits = 0;
	slab->flags = SLAB_FLAG_FREE;
	slab->memory = malloc(alloc->objects_per_slab * alloc->object_size);
	
	if(alloc->empty_list) alloc->empty_list->next = slab;
	slab->back = alloc->empty_list;
	alloc->empty_list = slab;
	slab->next = NULL;

	alloc->slab_count++;

	return slab;
}

void scSlabAllocatorDestroySlab(struct SlabAllocator *alloc, struct Slab *slab) {
	free(slab->memory);
	
	// remove it from whatever list its in and add it to the empty list
	if(slab->back) slab->back->next = slab->next;
	if(slab->next) slab->next->back = slab->back;

	// add it to the empty list
	alloc->empty_list->next = slab;
	slab->back = alloc->empty_list;
	alloc->empty_list = slab;

	free(slab);
}

void *scSlabAllocatorAllocateOnSlab(
		struct SlabAllocator *alloc, struct Slab *slab) {
	
	if(slab->flags == SLAB_FLAG_FULL) { 
		return NULL;
	}

	for(char i = 0; i < sizeof(slab->available_bits)*8; i++) {
		if((slab->available_bits & (0x1<<i)) !=  0) continue;
		// {		
			slab->available_bits |= (0x1<<i);
			alloc->active_objects++;
			
			if(slab->flags == SLAB_FLAG_FREE) {
				// add it to the partial 
				slab->flags = SLAB_FLAG_PARTIAL;
				
				if(slab->back) slab->back->next = slab->next;
				if(slab->next) slab->next->back = slab->back;
				if(slab->next == NULL && slab->back == NULL) alloc->empty_list = NULL;
				if(alloc->partial_list) alloc->partial_list->next = slab;

				slab->back = alloc->partial_list;
				alloc->partial_list = slab;
				slab->next = NULL;
			}

			if(slab->available_bits == 0xFFFFFFFF) {
				// add it to the full list
				slab->flags = SLAB_FLAG_FULL;

				if(slab->back) slab->back->next = slab->next;
				if(slab->next) slab->next->back = slab->back;
				if(slab->next == NULL && slab->back == NULL) alloc->partial_list = NULL;
				if(alloc->full_list) alloc->full_list->next = slab;

				slab->back = alloc->full_list;
				alloc->full_list = slab;
				slab->next = NULL;
			}

			return (slab->memory + (alloc->object_size*i));
		// }
	}

	slab->flags = SLAB_FLAG_FULL;
	printf("no block!");
	return NULL;
}

void scSlabAllocatorFreeOnSlab(
		struct SlabAllocator *alloc, struct Slab *slab, void *mem) {
	
	uint32_t index = ((uintptr_t)mem - (uintptr_t)slab->memory) / (alloc->object_size*8);

	if(slab->flags == SLAB_FLAG_FREE) {
		printf("can't free mem on a free slab\n");
	}

	printf("%i\n", index);

	if((slab->available_bits & (0x1<<index)) == 0) {
		printf("cant free memory that is not allocated");
		return;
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

	slab->available_bits ^= (0x1<<index);
	alloc->active_objects--;

	if(slab->available_bits == 0) {
		slab->flags = SLAB_FLAG_FREE;
		if(slab->back) slab->back->next = slab->next;
		if(slab->next) slab->next->back = slab->back;
		if(slab->next == NULL && slab->back == NULL) alloc->partial_list = NULL;
		if(alloc->empty_list) alloc->empty_list->next = slab;
		slab->back = alloc->empty_list;
		alloc->empty_list = slab;
		slab->next = NULL;
	}
}

struct Slab *scSlabAllocatorGetSlab(struct SlabAllocator *alloc, void *mem) {
	for(struct Slab *s = alloc->partial_list; s != NULL; s = s->back) {
		uintptr_t d = (uintptr_t)mem - (uintptr_t)s->memory;
		if(d >= 0 && d < (alloc->object_size*alloc->objects_per_slab))
			return s;
	}

	for(struct Slab *s = alloc->full_list; s != NULL; s = s->back) {
		uintptr_t d = (uintptr_t)mem - (uintptr_t)s->memory;
		if(d >= 0 && d < (alloc->object_size*alloc->objects_per_slab))
			return s;
	}

	return NULL;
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
	scSlabAllocatorFreeOnSlab(alloc, slab, mem);
}

void scDestroySlabAllocator(struct SlabAllocator *alloc) {
	for(struct Slab *s = alloc->empty_list; s != NULL; s = s->back) {
		free(s->memory);
		if(s->next != NULL) free(s->next);
	}

	for(struct Slab *s = alloc->partial_list; s != NULL; s = s->back) {
		free(s->memory);
		if(s->next != NULL) free(s->next);
	}

	for(struct Slab *s = alloc->full_list; s != NULL; s = s->back) {
		free(s->memory);
		if(s->next != NULL) free(s->next);
	}

	free(alloc->empty_list);
	free(alloc->partial_list);
	free(alloc->full_list);
}

void scAllocatorToString(struct SlabAllocator *alloc, size_t buf_size, char *str) {
	snprintf(str, buf_size, 
			"[active objects: %i, slabs: %i, obj size: %i, obj p slab: %u]", 
			alloc->active_objects, alloc->slab_count, alloc->object_size, alloc->objects_per_slab);
}

