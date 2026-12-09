#include <stdint.h>

void exc_handler(uint64_t slot, uint64_t *regs)
{
	(void)slot; (void)regs;
	for (;;) __asm__ volatile("wfe");
}

void secondary_main(uint64_t cpu_id)
{
	(void)cpu_id;
	for (;;) __asm__ volatile("wfe");
}

void shim_main(uintptr_t fdt)
{
	(void)fdt;
	/* Disable MediaTek MT6765 TopRGU hardware watchdog */
	*(volatile uint32_t *)0x10007000UL = 0x22000000U;

	volatile uint32_t *fb = (volatile uint32_t *)0x5e605000UL;
	for (int i = 0; i < 736 * 1440; i++)
		fb[i] = 0xffffffffU;

	for (;;)
		__asm__ volatile("wfe");
}
