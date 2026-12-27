/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _BAKASU_POLICY_ALLOC_H
#define _BAKASU_POLICY_ALLOC_H

#include "compat/kernel_compat.h"
#include "security.h"
#include "ss/policydb.h"

/*
 * BakaSU re-reads the active policy to make a private copy. HKIP cannot
 * release partial copies, so budget another policy's worth of pool space
 * before starting. Keep the live policy intact if the copy won't fit.
 */
static inline int ksu_read_policy_copy(struct policydb *db, void *fp)
{
	size_t used = READ_ONCE(selinux_pool.allocated);

	if (used > selinux_pool.cap - used) {
		pr_warn_once("BakaSU: not enough HKIP policy space for a copy (%zu/%zu bytes used)\n",
			     used, selinux_pool.cap);
		return -ENOMEM;
	}
	return policydb_read(db, fp);
}

#define policydb_read ksu_read_policy_copy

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
