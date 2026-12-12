
#include "snowcrash/slab_allocator.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <cmocka.h>

#include <snowcrash/core.h>
#include <stdio.h>
#include <string.h>

void test_slab_allocator(void **state) {
	
	struct ScSlabAllocator alloc;
	scCreateSlabAllocator(&alloc, 32); // slabs are 320 in size

	for (int x = 0; x < 10; x++) {
		void *mem = scSlabAllocatorAllocate(&alloc);
		memset(mem, 0xFF,32);
	}

	for(struct ScSlab *s = alloc.empty_list; s != NULL; s = s->back) {
		printf("empty: %p:%i\n", s, s->allocated_count);
	}

	for(struct ScSlab *s = alloc.partial_list; s != NULL; s = s->back) {
		printf("partial: %p:%i\n",s, s->allocated_count);
	}

	for(struct ScSlab *s = alloc.full_list; s != NULL; s = s->back) {
		printf("full: %p: back %p\n",s, s->back);
	}

	scDestroySlabAllocator(&alloc);

	(void) state;
}

