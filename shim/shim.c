/*
 * ios-cactus Milestone 1 bare-metal diagnostic boot shim for Redmi 6A (mt6765).
 * Probes both atag,videolfb-fb_base_l (buffers 0 & 1) and atag,videolfb word 0
 * (buffers 0 & 1) so whichever buffer LK's DISP_OVL0 is scanning out lights up
 * immediately with its own exact address + live CPU/FDT/RAM registers.
 */
#include <stdint.h>
#include "console.h"
#include "fdt.h"

static inline uint64_t r_currentel(void) { uint64_t v; __asm__ volatile("mrs %0, CurrentEL" : "=r"(v)); return v; }
static inline uint64_t r_midr(void)      { uint64_t v; __asm__ volatile("mrs %0, MIDR_EL1" : "=r"(v)); return v; }
static inline uint64_t r_mpidr(void)     { uint64_t v; __asm__ volatile("mrs %0, MPIDR_EL1" : "=r"(v)); return v; }
static inline uint64_t r_cntfrq(void)    { uint64_t v; __asm__ volatile("mrs %0, CNTFRQ_EL0" : "=r"(v)); return v; }
static inline uint64_t r_sctlr(void)     { uint64_t v; __asm__ volatile("mrs %0, SCTLR_EL1" : "=r"(v)); return v; }

static uint32_t le32(uintptr_t a) { return *(volatile uint32_t *)a; }
static uint32_t be32(uintptr_t a) { return __builtin_bswap32(*(volatile uint32_t *)a); }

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

static void draw_report(uintptr_t fb, const char *tag, uintptr_t fdt, uint64_t vram)
{
	if (fb < 0x40000000UL || fb >= 0xbf000000UL)
		return;

	con_set_fb(fb);
	con_clear(INDIGO);

	con_banner("==========================================", CYAN);
	con_banner("   IOS-CACTUS BARE-METAL SHIM  (MT6765)   ", GREEN);
	con_banner("   Xiaomi Redmi 6A  -  Milestone 1 OK!    ", WHITE);
	con_banner("==========================================", CYAN);
	con_skip();

	con_str("BUF_TAG", tag);
	con_hex("FB_BASE", fb);
	con_hex("FDT", fdt);
	con_hex("VRAM_SZ", vram);
	con_skip();

	con_hex("EL", (r_currentel() >> 2) & 3);
	con_hex("MIDR", r_midr());
	con_hex("MPIDR", r_mpidr());
	con_hex("CNTFRQ", r_cntfrq());
	con_hex("SCTLR", r_sctlr());
	con_skip();

	uint64_t rd_start = 0, rd_end = 0;
	fdt_chosen_u64(fdt, "linux,initrd-start", &rd_start);
	fdt_chosen_u64(fdt, "linux,initrd-end", &rd_end);
	con_hex("RD_START", rd_start);
	con_hex("RD_END", rd_end);

	uint32_t mlen = 0;
	uintptr_t mreg = fdt_find_prop(fdt, "memory", "reg", &mlen);
	if (mreg && mlen >= 16) {
		uint64_t base = ((uint64_t)be32(mreg) << 32) | be32(mreg + 4);
		uint64_t size = ((uint64_t)be32(mreg + 8) << 32) | be32(mreg + 12);
		con_hex("MEM_BASE", base);
		con_hex("MEM_SIZE", size);
	}

	con_skip();
	con_banner("Ready for Milestone 2: Apple XNU 8796!", GREEN);
	con_banner("Hold Power + VolDown for Fastboot.", YELLOW);
	__asm__ volatile("dsb sy" ::: "memory");
}

void shim_main(uintptr_t fdt)
{
	/* Disable MediaTek MT6765 TopRGU hardware watchdog */
	*(volatile uint32_t *)0x10007000UL = 0x22000000U;

	uint64_t fb_l = 0, fb_h = 0, vram = 0;
	fdt_chosen_u64(fdt, "atag,videolfb-fb_base_l", &fb_l);
	fdt_chosen_u64(fdt, "atag,videolfb-fb_base_h", &fb_h);
	fdt_chosen_u64(fdt, "atag,videolfb-vramSize", &vram);

	uintptr_t fb_a = (uintptr_t)((fb_h << 32) | fb_l);
	if (fb_a < 0x40000000UL || fb_a >= 0xbf000000UL)
		fb_a = 0x5e605000UL;

	uint32_t vlen = 0;
	uintptr_t vprop = fdt_find_prop(fdt, "chosen", "atag,videolfb", &vlen);
	uintptr_t fb_b = (vprop && vlen >= 4) ? (uintptr_t)le32(vprop) : 0x7f0d0000UL;
	if (fb_b < 0x40000000UL || fb_b >= 0xbf000000UL)
		fb_b = 0x7f0d0000UL;

	const uintptr_t page_sz = (uintptr_t)FB_STRIDE * FB_H; /* 0x408000 */

	draw_report(fb_a, "FB_A_BUF0", fdt, vram);
	draw_report(fb_a + page_sz, "FB_A_BUF1", fdt, vram);
	draw_report(fb_b, "FB_B_BUF0", fdt, vram);
	draw_report(fb_b + page_sz, "FB_B_BUF1", fdt, vram);

	for (;;)
		__asm__ volatile("wfe");
}
