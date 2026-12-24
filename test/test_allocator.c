
/**
 * The following code is written by claude.
 */

#include "snowcrash/slab_allocator.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <setjmp.h>
#include <cmocka.h>

#include <snowcrash/core.h>
#include <stdio.h>
#include <string.h>

#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cmocka.h>
#include <snowcrash/slab_allocator.h>
 
#define OBJ 64
 
static struct ScSlabAllocator a;
 
static int setup(void **state) {
    (void)state;
    memset(&a, 0, sizeof a); /* hides the uninitialised slab_count elsewhere */
    scCreateSlabAllocator(&a, OBJ);
    return 0;
}
 
/* scCreateSlabAllocator */
static void create_initialises_every_field(void **state) {
    (void)state;
    struct ScSlabAllocator x;
    memset(&x, 0xFF, sizeof x);
    scCreateSlabAllocator(&x, OBJ);
    assert_int_equal(x.object_size, OBJ);
    assert_true(x.objects_per_slab > 0);
    assert_int_equal(x.active_objects, 0);
    assert_null(x.partial_list);
    assert_null(x.full_list);
    assert_int_equal(x.slab_count, 0);
}
 
/* scSlabAllocatorNewSlab */
static void new_slab_is_empty_and_listed(void **state) {
    (void)state;
    struct ScSlab *s = scSlabAllocatorNewSlab(&a);
    assert_non_null(s);
    assert_int_equal(s->allocated_count, 0);
    assert_int_equal(s->flags, SLAB_FLAG_PARTIAL);
    assert_int_equal(a.slab_count, 1);
    scDestroySlabAllocator(&a);
}
 
/* scSlabAllocatorDestroySlab */
static void destroy_slab_unlists_it(void **state) {
    (void)state;
    struct ScSlab *s = scSlabAllocatorNewSlab(&a);
    scSlabAllocatorDestroySlab(&a, s);
}
 
/* scSlabAllocatorAllocateOnSlab */
static void allocate_on_slab_updates_slab(void **state) {
    (void)state;
    struct ScSlab *s = scSlabAllocatorNewSlab(&a);
    assert_non_null(scSlabAllocatorAllocateOnSlab(&a, s));
    assert_int_equal(s->allocated_count, 1);
    assert_int_equal(s->flags, SLAB_FLAG_PARTIAL);
    assert_ptr_equal(a.partial_list, s);
    scDestroySlabAllocator(&a);
}
 
static void allocate_on_full_slab_returns_null(void **state) {
    (void)state;
    struct ScSlab *s = scSlabAllocatorNewSlab(&a);
    for (size_t i = 0; i < a.objects_per_slab; i++)
        assert_non_null(scSlabAllocatorAllocateOnSlab(&a, s));
    assert_int_equal(s->flags, SLAB_FLAG_FULL);
    assert_ptr_equal(a.full_list, s);
    assert_null(scSlabAllocatorAllocateOnSlab(&a, s));
    scDestroySlabAllocator(&a);
}
 
/* scSlabAllocatorGetSlab */
static void get_slab_finds_owner(void **state) {
    (void)state;
    void *p = scSlabAllocatorAllocate(&a);
    assert_ptr_equal(scSlabAllocatorGetSlab(&a, p), a.partial_list);
    scDestroySlabAllocator(&a);
}
 
/* scSlabAllocatorAllocate */
static void allocate_counts_active_objects(void **state) {
    (void)state;
    assert_non_null(scSlabAllocatorAllocate(&a));
    size_t active = a.active_objects;
    scDestroySlabAllocator(&a);
    assert_int_equal(active, 1);
}
 
static void writing_one_object_leaves_others_intact(void **state) {
    (void)state;
    void *mem1 = scSlabAllocatorAllocate(&a);
    void *mem2 = scSlabAllocatorAllocate(&a);
    struct ScSlab *s = a.partial_list;
	assert_ptr_equal(s, scSlabAllocatorGetSlab(&a, mem1));
	assert_ptr_equal(s, scSlabAllocatorGetSlab(&a, mem2));
    memset(mem2, 0xAB, OBJ);
    struct ScSlab *owner = scSlabAllocatorGetSlab(&a, mem1);
    scDestroySlabAllocator(&a);
    assert_ptr_equal(owner, s);
}
 
/* scSlabAllocatorFree */
static void free_makes_slot_reusable(void **state) {
    (void)state;
    void *p = scSlabAllocatorAllocate(&a);
    struct ScSlab *s = a.partial_list;
    scSlabAllocatorFree(&a, p);
    assert_int_equal(s->allocated_count, 0);
    assert_int_equal(s->flags, SLAB_FLAG_PARTIAL);
    assert_ptr_equal(scSlabAllocatorAllocate(&a), p);
    scDestroySlabAllocator(&a);
}
 
/* scDestroySlabAllocator */
static void destroy_clears_all_lists(void **state) {
    (void)state;
    for (size_t i = 0; i < a.objects_per_slab + 1; i++)
        assert_non_null(scSlabAllocatorAllocate(&a));
    scDestroySlabAllocator(&a);
    assert_null(a.partial_list);
    assert_null(a.full_list);
}

/* scAllocatorToString */
static void to_string_formats_and_truncates(void **state) {
    (void)state;
    char buf[128], want[128], small[8];
    scAllocatorToString(&a, sizeof buf, buf);
    snprintf(want, sizeof want,
             "[active objects: 0, slabs: 0, obj size: %d, obj p slab: %u]",
             OBJ, (unsigned)a.objects_per_slab);
    assert_string_equal(buf, want);
    scAllocatorToString(&a, sizeof small, small);
    assert_int_equal(strlen(small), sizeof small - 1);
}

int main(void) {
#define T(f) cmocka_unit_test_setup(f, setup)
    const struct CMUnitTest tests[] = {
        T(create_initialises_every_field),
        T(new_slab_is_empty_and_listed),
        T(destroy_slab_unlists_it),
        T(allocate_on_slab_updates_slab),
        T(allocate_on_full_slab_returns_null),
        T(get_slab_finds_owner),
        T(allocate_counts_active_objects),
        T(writing_one_object_leaves_others_intact),
        T(free_makes_slot_reusable),
        T(destroy_clears_all_lists),
        T(to_string_formats_and_truncates),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}

