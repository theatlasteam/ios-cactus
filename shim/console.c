#include "console.h"
#include "font.h"

#define SCALE		2
#define CH_W		(8 * SCALE)
#define CH_H		(16 * SCALE)
#define MARGIN		20
#define LABEL_COLS	10

static volatile uint32_t *con_fb;
static uint32_t con_bg;
static int row;

/* Mirror all console text into cactus pstore (0x47c90000) for recovery pull */
#define PSTORE_BASE	0x47c90000UL
#define PSTORE_MAX	0x00010000UL
static uint32_t pstore_pos;

static void pstore_putc(char c)
{
	if (pstore_pos < PSTORE_MAX - 1) {
		volatile char *p = (volatile char *)PSTORE_BASE;
		p[pstore_pos++] = c;
		p[pstore_pos] = 0;
	}
}

static void pstore_puts(const char *s)
{
	while (*s)
		pstore_putc(*s++);
}

void con_set_fb(uintptr_t base)
{
	con_fb = (volatile uint32_t *)base;
}

void con_clear(uint32_t bg)
{
	pstore_pos = 0;
	pstore_puts("=== ios-cactus shim log ===\n");
	if (con_fb) {
		for (int y = 0; y < FB_H; y++) {
			volatile uint32_t *line = con_fb + y * (FB_STRIDE / 4);
			for (int x = 0; x < FB_W; x++)
				line[x] = bg;
		}
	}
	con_bg = bg;
	row = 0;
}

static void put_char(int col, char ch, uint32_t fg)
{
	if (!con_fb)
		return;
	if (ch < 0x20 || ch > 0x7e)
		ch = '?';
	const unsigned char *g = font8x16[ch - 0x20];
	int x0 = MARGIN + col * CH_W, y0 = MARGIN + row * CH_H;
	if (x0 + CH_W > FB_W || y0 + CH_H > FB_H)
		return;
	for (int gy = 0; gy < 16; gy++) {
		for (int gx = 0; gx < 8; gx++) {
			uint32_t c = (g[gy] & (0x80 >> gx)) ? fg : con_bg;
			for (int sy = 0; sy < SCALE; sy++) {
				volatile uint32_t *p = con_fb + (y0 + gy * SCALE + sy) * (FB_STRIDE / 4)
						       + x0 + gx * SCALE;
				for (int sx = 0; sx < SCALE; sx++)
					p[sx] = c;
			}
		}
	}
}

static int put_str(int col, const char *s, uint32_t fg)
{
	while (*s)
		put_char(col++, *s++, fg);
	return col;
}

static void fmt_hex(char *buf, uint64_t v, int digits)
{
	static const char hex[] = "0123456789ABCDEF";
	for (int i = 0; i < digits; i++)
		buf[i] = hex[(v >> (4 * (digits - 1 - i))) & 0xf];
	buf[digits] = 0;
}

void con_skip(void)
{
	pstore_putc('\n');
	row++;
}

void con_banner(const char *s, uint32_t fg)
{
	pstore_puts(s);
	pstore_putc('\n');
	put_str(0, s, fg);
	row++;
}

void con_str(const char *label, const char *s)
{
	pstore_puts(label);
	pstore_puts(" ");
	pstore_puts(s);
	pstore_putc('\n');
	put_str(0, label, YELLOW);
	put_str(LABEL_COLS, s, WHITE);
	row++;
}

void con_hex(const char *label, uint64_t v)
{
	char buf[19];
	buf[0] = '0';
	buf[1] = 'x';
	fmt_hex(buf + 2, v, 16);
	con_str(label, buf);
}

void con_hex2(const char *label, const char *a, uint32_t va, const char *b, uint32_t vb)
{
	char buf[9];
	int col = put_str(0, label, YELLOW);
	col = col < LABEL_COLS ? LABEL_COLS : col + 1;
	col = put_str(col, a, YELLOW);
	fmt_hex(buf, va, 8);
	pstore_puts(label);
	pstore_puts(" ");
	pstore_puts(a);
	pstore_puts(buf);
	col = put_str(col, buf, WHITE);
	if (b) {
		col = put_str(col + 1, b, YELLOW);
		fmt_hex(buf, vb, 8);
		pstore_puts(" ");
		pstore_puts(b);
		pstore_puts(buf);
		put_str(col, buf, WHITE);
	}
	pstore_putc('\n');
	row++;
}
