
#include "snowcrash/slab_allocator.h"
#include "test_allocator.h"
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <cmocka.h>

#include <snowcrash/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
	const struct CMUnitTest allocator[] = {
		cmocka_unit_test(test_slab_allocator)
	};

	int failed = cmocka_run_group_tests_name("Allocator", allocator, NULL, NULL);

    return failed;
}
