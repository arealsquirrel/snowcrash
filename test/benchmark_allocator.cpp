

#include <cstring>

extern "C" {
	#include "snowcrash/slab_allocator.h"
}

#include <benchmark/benchmark.h>
#include <cstdlib>

static void BM_SlabAllocation(benchmark::State& state) {

	struct ScSlabAllocator alloc;
	scCreateSlabAllocator(&alloc, 32); // slabs are 320 in size

	for (auto _ : state) {
		void *m = scSlabAllocatorAllocate(&alloc);
		memset(m, 0xFF, 32);
	}

	scDestroySlabAllocator(&alloc);
}

static void BM_MallocFree(benchmark::State& state) {
	for (auto _ : state) {
		void *m = malloc(32);
		memset(m, 0xFF, 32);
	}
}

BENCHMARK(BM_SlabAllocation)->Range(8, 8<<10);
BENCHMARK(BM_MallocFree)->Range(8, 8<<10);

// Only include this if you are NOT linking benchmark_main_dep
BENCHMARK_MAIN();


