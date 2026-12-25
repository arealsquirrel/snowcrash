

#include <cstring>

extern "C" {
	#include "snowcrash/slab_allocator.h"
}

#include <benchmark/benchmark.h>
#include <cstdlib>


// Number of objects allocated per batch.
constexpr size_t BATCH_SIZE = 1024;

// ------------------------------------------------------------
// Single allocation / free benchmarks
// ------------------------------------------------------------

static void BM_Slab_AllocateFree(benchmark::State& state)
{
    const size_t object_size = state.range(0);

    ScSlabAllocator allocator{};
    scCreateSlabAllocator(&allocator, object_size);

    for (auto _ : state)
    {
        void* ptr = scSlabAllocatorAllocate(&allocator);

        benchmark::DoNotOptimize(ptr);

        scSlabAllocatorFree(&allocator, ptr);
    }

    scDestroySlabAllocator(&allocator);

    state.SetItemsProcessed(state.iterations());
}

static void BM_Malloc_AllocateFree(benchmark::State& state)
{
    const size_t object_size = state.range(0);

    for (auto _ : state)
    {
        void* ptr = std::malloc(object_size);

        benchmark::DoNotOptimize(ptr);

        std::free(ptr);
    }

    state.SetItemsProcessed(state.iterations());
}

// ------------------------------------------------------------
// Batch allocation / free benchmarks
// ------------------------------------------------------------

static void BM_Slab_Batch(benchmark::State& state)
{
    const size_t object_size = state.range(0);

    ScSlabAllocator allocator{};
    scCreateSlabAllocator(&allocator, object_size);

    std::vector<void*> objects(BATCH_SIZE);

    for (auto _ : state)
    {
        // Allocate a batch.
        for (size_t i = 0; i < BATCH_SIZE; ++i)
        {
            objects[i] = scSlabAllocatorAllocate(&allocator);
            benchmark::DoNotOptimize(objects[i]);
        }

        benchmark::ClobberMemory();

        // Free the batch.
        for (size_t i = 0; i < BATCH_SIZE; ++i)
        {
            scSlabAllocatorFree(&allocator, objects[i]);
        }
    }

    scDestroySlabAllocator(&allocator);

    state.SetItemsProcessed(state.iterations() * BATCH_SIZE);
}

static void BM_Malloc_Batch(benchmark::State& state)
{
    const size_t object_size = state.range(0);

    std::vector<void*> objects(BATCH_SIZE);

    for (auto _ : state)
    {
        // Allocate a batch.
        for (size_t i = 0; i < BATCH_SIZE; ++i)
        {
            objects[i] = std::malloc(object_size);
            benchmark::DoNotOptimize(objects[i]);
        }

        benchmark::ClobberMemory();

        // Free the batch.
        for (size_t i = 0; i < BATCH_SIZE; ++i)
        {
            std::free(objects[i]);
        }
    }

    state.SetItemsProcessed(state.iterations() * BATCH_SIZE);
}


#define ALLOCATE_BATCH(allocator, objects, count) \
    scSlabAllocatorAllocateBatch((allocator), (objects), (count))

// ------------------------------------------------------------
// Slab allocator: allocation only
// Freeing happens outside the measured section.
// ------------------------------------------------------------
static void BM_Slab_BatchAllocateOnly(benchmark::State& state)
{
    const size_t object_size = state.range(0);
    const size_t batch_size = state.range(1);

    ScSlabAllocator allocator;
    scCreateSlabAllocator(&allocator, object_size);

    std::vector<void*> objects(batch_size);

    for (auto _ : state)
    {
        ALLOCATE_BATCH(&allocator, objects.data(), batch_size);

        for (void* ptr : objects)
            benchmark::DoNotOptimize(ptr);

        benchmark::ClobberMemory();

        state.PauseTiming();

        for (void* ptr : objects)
            scSlabAllocatorFree(&allocator, ptr);

        state.ResumeTiming();
    }

    state.SetItemsProcessed(
        static_cast<int64_t>(state.iterations()) * batch_size
    );

    state.SetBytesProcessed(
        static_cast<int64_t>(state.iterations()) *
        batch_size * object_size
    );

    scDestroySlabAllocator(&allocator);
}

// ------------------------------------------------------------
// malloc: allocation only
// Freeing happens outside the measured section.
// ------------------------------------------------------------
static void BM_Malloc_BatchAllocateOnly(benchmark::State& state)
{
    const size_t object_size = state.range(0);
    const size_t batch_size = state.range(1);

    std::vector<void*> objects(batch_size);

    for (auto _ : state)
    {
        for (size_t i = 0; i < batch_size; ++i)
        {
            objects[i] = std::malloc(object_size);
            benchmark::DoNotOptimize(objects[i]);
        }

        benchmark::ClobberMemory();

        state.PauseTiming();

        for (void* ptr : objects)
            std::free(ptr);

        state.ResumeTiming();
    }

    state.SetItemsProcessed(
        static_cast<int64_t>(state.iterations()) * batch_size
    );

    state.SetBytesProcessed(
        static_cast<int64_t>(state.iterations()) *
        batch_size * object_size
    );
}

// ------------------------------------------------------------
// Slab allocator: allocation + free
// ------------------------------------------------------------
static void BM_Slab_BatchAllocateFree(benchmark::State& state)
{
    const size_t object_size = state.range(0);
    const size_t batch_size = state.range(1);

    ScSlabAllocator allocator;
    scCreateSlabAllocator(&allocator, object_size);

    std::vector<void*> objects(batch_size);

    for (auto _ : state)
    {
        ALLOCATE_BATCH(&allocator, objects.data(), batch_size);

        benchmark::ClobberMemory();

        for (void* ptr : objects)
            scSlabAllocatorFree(&allocator, ptr);
    }

    state.SetItemsProcessed(
        static_cast<int64_t>(state.iterations()) * batch_size
    );

    state.SetBytesProcessed(
        static_cast<int64_t>(state.iterations()) *
        batch_size * object_size
    );

    scDestroySlabAllocator(&allocator);
}

// ------------------------------------------------------------
// malloc: allocation + free
// ------------------------------------------------------------
static void BM_Malloc_BatchAllocateFree(benchmark::State& state)
{
    const size_t object_size = state.range(0);
    const size_t batch_size = state.range(1);

    std::vector<void*> objects(batch_size);

    for (auto _ : state)
    {
        for (size_t i = 0; i < batch_size; ++i)
        {
            objects[i] = std::malloc(object_size);
            benchmark::DoNotOptimize(objects[i]);
        }

        benchmark::ClobberMemory();

        for (void* ptr : objects)
            std::free(ptr);
    }

    state.SetItemsProcessed(
        static_cast<int64_t>(state.iterations()) * batch_size
    );

    state.SetBytesProcessed(
        static_cast<int64_t>(state.iterations()) *
        batch_size * object_size
    );
}

// ------------------------------------------------------------
// Register benchmarks
// ------------------------------------------------------------

#define REGISTER_BATCH_BENCHMARKS(function) \
    BENCHMARK(function)->Args({256, 1});    \
    BENCHMARK(function)->Args({256, 8});    \
    BENCHMARK(function)->Args({256, 32});   \
    BENCHMARK(function)->Args({256, 128});  \
    BENCHMARK(function)->Args({256, 512});  \
    BENCHMARK(function)->Args({256, 1024}); \

REGISTER_BATCH_BENCHMARKS(BM_Slab_BatchAllocateOnly)
REGISTER_BATCH_BENCHMARKS(BM_Malloc_BatchAllocateOnly)
REGISTER_BATCH_BENCHMARKS(BM_Slab_BatchAllocateFree)
REGISTER_BATCH_BENCHMARKS(BM_Malloc_BatchAllocateFree)

// ------------------------------------------------------------
// Benchmark registration
// ------------------------------------------------------------

#define REGISTER_ALLOCATOR_BENCHMARKS(name) \
    BENCHMARK(name)->Arg(16)->Arg(32)->Arg(64) \
                   ->Arg(128)->Arg(256)->Arg(512)

REGISTER_ALLOCATOR_BENCHMARKS(BM_Slab_AllocateFree);
REGISTER_ALLOCATOR_BENCHMARKS(BM_Malloc_AllocateFree);

REGISTER_ALLOCATOR_BENCHMARKS(BM_Slab_Batch);
REGISTER_ALLOCATOR_BENCHMARKS(BM_Malloc_Batch);

BENCHMARK_MAIN();

