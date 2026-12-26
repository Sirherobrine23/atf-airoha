#
# Copyright (c) 2026, Airoha/EcoNet TF-A contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

# ECNT/Airoha platform defaults (moved out of make_helpers/defaults.mk)
RESET_TO_BL2			:= 1
BL2_IN_XIP_MEM			:= 1
DECRYPTION_SUPPORT		:= aes_gcm
DYN_DISABLE_AUTH		:= 1
GENERATE_COT			:= 1
SAVE_KEYS			:= 1
TRUSTED_BOARD_BOOT		:= 1
ENABLE_CONSOLE_GETC		:= 1
CTX_INCLUDE_AARCH32_REGS	:= 1
E				:= 0

ifneq ($(TCSUPPORT_CPU_EN7581)$(TCSUPPORT_CPU_AN7583)$(TCSUPPORT_CPU_AN7552),)
INIT_UNUSED_NS_EL2		:= 0
else
INIT_UNUSED_NS_EL2		:= 1
endif
