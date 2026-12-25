#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <cmocka.h>

#include <snowcrash/slab_allocator.h>

/*
 * Tests assume the allocator has been corrected to satisfy the intended
 * allocator contract. In particular, a returned object pointer must be
 * the pointer passed to scSlabAllocatorFree().
 *
 * Use 256-byte objects so objects_per_slab fits in the allocator's current
 * uint8_t field (normally 255 objects with a 64-byte slab header).
 */
#define TEST_OBJECT_SIZE 256u

static struct ScSlabAllocator allocator;

static int setup_allocator(void **state)
{
    (void)state;
    memset(&allocator, 0, sizeof(allocator));
    scCreateSlabAllocator(&allocator, TEST_OBJECT_SIZE);
    return 0;
}

static int teardown_allocator(void **state)
{
    (void)state;
    scDestroySlabAllocator(&allocator);
    return 0;
}

static void test_create_initializes_allocator(void **state)
{
    (void)state;

    assert_int_equal(allocator.object_size, TEST_OBJECT_SIZE);
    assert_true(allocator.objects_per_slab > 0);
    assert_int_equal(allocator.active_objects, 0);
    assert_int_equal(allocator.slab_count, 0);
    assert_null(allocator.partial_list);
    assert_null(allocator.full_list);
}

static void test_new_slab_initializes_and_links_slab(void **state)
{
    (void)state;

    struct ScSlab *slab = scSlabAllocatorNewSlab(&allocator);

    assert_non_null(slab);
    assert_ptr_equal(allocator.partial_list, slab);
    assert_null(allocator.full_list);
    assert_null(slab->back);
    assert_null(slab->next);
    assert_int_equal(slab->allocated_count, 0);
	assert_true(slab->allocated_count < allocator.objects_per_slab);
    assert_int_equal(allocator.slab_count, 1);

    assert_int_equal((uintptr_t)slab % SC_SLAB_ALLOC_PAGE_SIZE, 0);
    assert_int_equal((uintptr_t)slab->memory % 16u, 0);
}

static void test_get_slab_returns_containing_slab(void **state)
{
    (void)state;

    void *object = scSlabAllocatorAllocate(&allocator);
    assert_non_null(object);

    struct ScSlab *slab = scSlabAllocatorGetSlab(&allocator, object);
    assert_non_null(slab);
    assert_ptr_equal(slab, allocator.partial_list);
    assert_true((uintptr_t)object >= (uintptr_t)slab->memory);
    assert_true((uintptr_t)object <
                (uintptr_t)slab + SC_SLAB_ALLOC_PAGE_SIZE);
}

static void test_allocate_returns_aligned_unique_objects(void **state)
{
    (void)state;

    const size_t count = 8;
    void *objects[8] = {0};

    for (size_t i = 0; i < count; ++i) {
        objects[i] = scSlabAllocatorAllocate(&allocator);
        assert_non_null(objects[i]);
        assert_int_equal((uintptr_t)objects[i] % 16u, 0);
        assert_int_equal(allocator.active_objects, i + 1);
    }

    for (size_t i = 0; i < count; ++i) {
        for (size_t j = i + 1; j < count; ++j) {
            assert_ptr_not_equal(objects[i], objects[j]);
        }
    }

    assert_int_equal(allocator.slab_count, 1);
    assert_int_equal(allocator.partial_list->allocated_count, count);
}

static void test_allocate_on_slab_increments_counts(void **state)
{
    (void)state;

    struct ScSlab *slab = scSlabAllocatorNewSlab(&allocator);
    assert_non_null(slab);

    void *object = scSlabAllocatorAllocateOnSlab(&allocator, slab);

    assert_non_null(object);
    assert_int_equal(slab->allocated_count, 1);
    assert_int_equal(allocator.active_objects, 1);
	assert_true(slab->allocated_count < allocator.objects_per_slab);
}

static void test_slab_becomes_full_at_capacity(void **state)
{
    (void)state;

    const size_t capacity = allocator.objects_per_slab;
    void **objects = calloc(capacity, sizeof(*objects));
    assert_non_null(objects);

    for (size_t i = 0; i < capacity; ++i) {
        objects[i] = scSlabAllocatorAllocate(&allocator);
        assert_non_null(objects[i]);
    }

    assert_int_equal(allocator.active_objects, capacity);
    assert_int_equal(allocator.slab_count, 1);
    assert_null(allocator.partial_list);
    assert_non_null(allocator.full_list);
	assert_int_equal(
		allocator.full_list->allocated_count,
		allocator.objects_per_slab
	);
    assert_int_equal(allocator.full_list->allocated_count, capacity);

    /* A full slab must reject further allocations made directly on it. */
    assert_null(scSlabAllocatorAllocateOnSlab(&allocator,
                                               allocator.full_list));

    free(objects);
}

static void test_freeing_from_full_slab_moves_it_to_partial(void **state)
{
    (void)state;

    const size_t capacity = allocator.objects_per_slab;
    void **objects = calloc(capacity, sizeof(*objects));
    assert_non_null(objects);

    for (size_t i = 0; i < capacity; ++i) {
        objects[i] = scSlabAllocatorAllocate(&allocator);
        assert_non_null(objects[i]);
    }

    struct ScSlab *slab = allocator.full_list;
    assert_non_null(slab);

    scSlabAllocatorFree(&allocator, objects[capacity - 1]);

    assert_int_equal(allocator.active_objects, capacity - 1);
    assert_int_equal(slab->allocated_count, capacity - 1);
	assert_true(slab->allocated_count < allocator.objects_per_slab);
    assert_null(allocator.full_list);

    free(objects);
}

static void test_free_decrements_counts_and_allows_reuse(void **state)
{
    (void)state;

    void *first = scSlabAllocatorAllocate(&allocator);
    assert_non_null(first);
    assert_int_equal(allocator.active_objects, 1);

    scSlabAllocatorFree(&allocator, first);

    assert_int_equal(allocator.active_objects, 0);
    assert_int_equal(allocator.partial_list->allocated_count, 0);

    void *second = scSlabAllocatorAllocate(&allocator);
    assert_non_null(second);
    assert_ptr_equal(second, first);
    assert_int_equal(allocator.active_objects, 1);
}

static void test_multiple_slabs_are_created_when_capacity_is_exhausted(
    void **state)
{
    (void)state;

    const size_t capacity = allocator.objects_per_slab;
    const size_t count = capacity + 1;
    void **objects = calloc(count, sizeof(*objects));
    assert_non_null(objects);

    for (size_t i = 0; i < count; ++i) {
        objects[i] = scSlabAllocatorAllocate(&allocator);
        assert_non_null(objects[i]);
    }

    assert_int_equal(allocator.slab_count, 2);
    assert_int_equal(allocator.active_objects, count);
    assert_non_null(allocator.partial_list);
    assert_non_null(allocator.full_list);
    assert_ptr_not_equal(allocator.partial_list, allocator.full_list);

    for (size_t i = 0; i < count; ++i) {
        for (size_t j = i + 1; j < count; ++j) {
            assert_ptr_not_equal(objects[i], objects[j]);
        }
    }

    free(objects);
}

static void test_destroy_slab_unlinks_and_updates_count(void **state)
{
    (void)state;

    struct ScSlab *first = scSlabAllocatorNewSlab(&allocator);
    struct ScSlab *second = scSlabAllocatorNewSlab(&allocator);

    assert_non_null(first);
    assert_non_null(second);
    assert_int_equal(allocator.slab_count, 2);

    /* New slabs are pushed at the head, so second is currently the head. */
    scSlabAllocatorDestroySlab(&allocator, second);

    /*
     * Preserve a valid list before assertions. The current implementation
     * does not update partial_list when destroying its head, so otherwise
     * teardown could follow a pointer to freed memory.
     */
    struct ScSlab *observed_head = allocator.partial_list;
    uint16_t observed_count = allocator.slab_count;
    allocator.partial_list = first;

    assert_int_equal(observed_count, 1);
    assert_ptr_equal(observed_head, first);
    assert_null(first->back);
    assert_null(first->next);
}

static void test_slab_allocate_batch(void **state) {
    (void)state;

	size_t count = 10000;

	void *objects[count];
	scSlabAllocatorAllocateBatch(&allocator, (void*)objects, count);

    for (size_t i = 0; i < count; ++i) {
        for (size_t j = i + 1; j < count; ++j) {
			memset(objects[j], 0xAB, TEST_OBJECT_SIZE);
            assert_ptr_not_equal(objects[i], objects[j]);
        }
    }
}

static void test_allocator_to_string_reports_state(void **state)
{
    (void)state;

    char buffer[256] = {0};
    void *object = scSlabAllocatorAllocate(&allocator);
    assert_non_null(object);

    scAllocatorToString(&allocator, sizeof(buffer), buffer);

    assert_non_null(strstr(buffer, "active objects: 1"));
    assert_non_null(strstr(buffer, "slabs: 1"));
    assert_non_null(strstr(buffer, "obj size: 256"));
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test_setup_teardown(
            test_create_initializes_allocator,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_new_slab_initializes_and_links_slab,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_get_slab_returns_containing_slab,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_allocate_returns_aligned_unique_objects,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_allocate_on_slab_increments_counts,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_slab_becomes_full_at_capacity,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_freeing_from_full_slab_moves_it_to_partial,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_free_decrements_counts_and_allows_reuse,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_multiple_slabs_are_created_when_capacity_is_exhausted,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_destroy_slab_unlinks_and_updates_count,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_allocator_to_string_reports_state,
            setup_allocator, teardown_allocator),
        cmocka_unit_test_setup_teardown(
            test_slab_allocate_batch,
            setup_allocator, teardown_allocator),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}

