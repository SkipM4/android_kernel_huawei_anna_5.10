/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _BAKASU_POLICY_ALLOC_H
#define _BAKASU_POLICY_ALLOC_H

#include "compat/kernel_compat.h"
#include "security.h"

/*
 * policydb_hkip.c allocates the type map, type index and type names from
 * selinux_pool. Grow them in the same pool: individual entries cannot be
 * passed to kvfree(). Only BakaSU's sepolicy.o uses this adapter.
 */
static inline void *ksu_grow_policy_array(const void *old, size_t old_size,
					  size_t new_size, gfp_t flags)
{
	void *array;

	if (new_size <= old_size)
		return (void *)old;
	array = pmalloc(&selinux_pool, new_size, PRMEM_NO_FLAGS);
	if (array)
		memcpy(array, old, old_size);
	return array;
}

#define ksu_compat_kvrealloc ksu_grow_policy_array

#endif
