#pragma once
#include <stdint.h>

#define FB_W		720
#define FB_H		1440
#define FB_STRIDE	2944	/* 736 pixels * 4 bytes (MT6765 32-pixel aligned stride) */

#define INDIGO		0xff1a237eU
#define BLACK		0xff000000U
#define WHITE		0xffffffffU
#define YELLOW		0xffffeb3bU
#define GREEN		0xff69f0aeU
#define RED		0xffff5252U
#define CYAN		0xff40c4ffU

void con_set_fb(uintptr_t base);
void con_clear(uint32_t bg);
void con_skip(void);
void con_banner(const char *s, uint32_t fg);
void con_str(const char *label, const char *s);
void con_hex(const char *label, uint64_t v);
void con_hex2(const char *label, const char *a, uint32_t va, const char *b, uint32_t vb);
