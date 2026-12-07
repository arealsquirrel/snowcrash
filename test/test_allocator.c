
#include "snowcrash/allocator.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <cmocka.h>

#include <snowcrash/core.h>
#include <stdio.h>
#include <string.h>

void test_slab_allocator(void **state) {
	
	struct SlabAllocator alloc;
	scCreateSlabAllocator(&alloc, 32); // slabs are 320 in size
	
	for (int x = 0; x < 40; x++) {
		scSlabAllocatorAllocate(&alloc);
	}

	for(struct Slab *s = alloc.empty_list; s != NULL; s = s->back) {
		printf("empty: %p:%b\n", s, s->available_bits);
	}

	for(struct Slab *s = alloc.partial_list; s != NULL; s = s->back) {
		printf("partial: %p:%b\n",s, s->available_bits);
	}

	for(struct Slab *s = alloc.full_list; s != NULL; s = s->back) {
		printf("full: %p:%b\n",s, s->available_bits);
	}

	char str[128];
	scAllocatorToString(&alloc, 128, str);
	printf("%s\n", str);

	scDestroySlabAllocator(&alloc);

	(void) state;
}

