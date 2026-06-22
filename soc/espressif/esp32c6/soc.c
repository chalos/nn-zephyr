/*
 * Copyright (c) 2023-2025 Espressif Systems (Shanghai) Co., Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <soc.h>
#include <soc_init.h>
#include <flash_init.h>
#include <esp_private/cache_utils.h>
#include <esp_private/system_internal.h>
#include <esp_timer.h>
#include <efuse_virtual.h>
#include <esp_rom_serial_output.h>
#include <esp_rom_sys.h>
#include <zephyr/drivers/interrupt_controller/intc_esp32.h>
#include <zephyr/kernel_structs.h>
#include <zephyr/arch/common/init.h>

extern void esp_reset_reason_init(void);
extern FUNC_NORETURN void z_cstart(void);

void IRAM_ATTR __esp_platform_app_start(void)
{
	esp_reset_reason_init();

	esp_timer_early_init();

	esp_flash_config();

	esp_efuse_init_virtual();

	/* Start Zephyr */
	z_cstart();

	CODE_UNREACHABLE;
}

void IRAM_ATTR __esp_platform_mcuboot_start(void)
{
	/* Start Zephyr */
	z_cstart();

	CODE_UNREACHABLE;
}

/* Boot-time static default printk handler, possibly to be overridden later. */
int IRAM_ATTR arch_printk_char_out(int c)
{
	if (c == '\n') {
		esp_rom_output_tx_one_char('\r');
	}
	esp_rom_output_tx_one_char(c);
	return 0;
}

void sys_arch_reboot(int type)
{
	/* Use digital-core reset (RESET_REASON_CORE_SW, 0x03) so the cache /
	 * MMU / MSPI controller don't carry the running app's state into ROM
	 * stage-1's load of MCUboot.bin on the next boot.
	 *
	 * The default esp_restart() path ends in esp_rom_software_reset_cpu(0)
	 * which only resets the CPU core (RESET_REASON_CPU0_SW, 0x0C) — the
	 * cache/MMU mapping survives, and ROM stage-1 ends up reading the
	 * MCUboot.bin image through whatever flash mapping the app left behind.
	 * On `mesh ota apply` that gives the silent-after-ROM-banner hang
	 * which previously required an operator cold-cycle to recover.
	 *
	 * See feedback_mcuboot_warm_reset_swap_hang.md.
	 */
	esp_rom_software_reset_system();
}
