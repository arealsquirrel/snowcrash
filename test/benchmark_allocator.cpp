

extern "C" {
	#include "snowcrash/allocator.h"
}

#include <benchmark/benchmark.h>
#include <cstdlib>

static void BM_SlabAllocation(benchmark::State& state) {

	struct SlabAllocator alloc;
	scCreateSlabAllocator(&alloc, 32); // slabs are 320 in size

	for (auto _ : state) {
		scSlabAllocatorAllocate(&alloc);
	}
}

static void BM_MallocFree(benchmark::State& state) {
	for (auto _ : state) {
		void *m = malloc(32);
		((char*)m)[0] = 'a';
	}
}

BENCHMARK(BM_SlabAllocation);
BENCHMARK(BM_MallocFree);

// Only include this if you are NOT linking benchmark_main_dep
BENCHMARK_MAIN();


