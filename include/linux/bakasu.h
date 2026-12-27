/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_BAKASU_H
#define _LINUX_BAKASU_H

#include <linux/types.h>

struct filename;
struct stat;
struct stat64;

/* BakaSU's built-in, non-GKI interface. */
int ksu_handle_execveat(int *fd, struct filename **filename, void *argv,
			void *envp, int *flags);
int ksu_handle_faccessat(int *dfd, const char __user **filename, int *mode,
			 int *flags);
int ksu_handle_stat(int *dfd, const char __user **filename, int *flags);
void ksu_handle_newfstat_ret(unsigned int *fd, struct stat __user **statbuf);
void ksu_handle_fstat64_ret(unsigned long *fd, struct stat64 __user **statbuf);
int ksu_handle_sys_reboot(int magic1, int magic2, unsigned int cmd,
			  void __user **arg);

#endif
