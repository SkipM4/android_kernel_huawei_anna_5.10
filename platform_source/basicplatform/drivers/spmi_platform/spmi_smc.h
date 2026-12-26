/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright (c) Huawei Technologies Co., Ltd. 2020-2020. All rights reserved. */
#ifndef SPMI_PLATFORM_SMC_H
#define SPMI_PLATFORM_SMC_H

#include <linux/arm-smccc.h>
#include <platform_include/see/bl31_smc.h>

/* BL31 takes the operation in x1, not in the low bits of the service ID. */
static inline int atfd_spmi_smc(u32 op, u8 sid, u16 addr, u8 data)
{
	struct arm_smccc_res res;

#ifndef CONFIG_LIBLINUX
	arm_smccc_smc(SPMI_FID_VALUE, op, sid, addr, data, 0, 0, 0, &res);
#else
	arm_smccc_1_1_smc(SPMI_FID_VALUE, op, sid, addr, data, 0, 0, 0, &res);
#endif
	return (int)res.a0;
}

#endif
