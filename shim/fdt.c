#include "fdt.h"

#define FDT_MAGIC	0xd00dfeed
#define FDT_BEGIN_NODE	1
#define FDT_END_NODE	2
#define FDT_PROP	3
#define FDT_NOP		4
#define FDT_END		9

static uint32_t be32(uintptr_t a)
{
	return __builtin_bswap32(*(volatile uint32_t *)a);
}

static int streq(const char *a, const char *b)
{
	while (*a && *a == *b)
		a++, b++;
	return *a == *b;
}

static int strprefix_node(const char *node_name, const char *target)
{
	while (*target && *node_name == *target)
		node_name++, target++;
	return *target == 0 && (*node_name == 0 || *node_name == '@');
}

static uintptr_t align4(uintptr_t a)
{
	return (a + 3) & ~3UL;
}

static uintptr_t skip_str(uintptr_t p)
{
	while (*(volatile char *)p)
		p++;
	return p + 1;
}

uintptr_t fdt_find_prop(uintptr_t fdt, const char *node, const char *prop, uint32_t *out_len)
{
	if (!fdt || be32(fdt) != FDT_MAGIC)
		return 0;
	uintptr_t p = fdt + be32(fdt + 8);
	uintptr_t strings = fdt + be32(fdt + 12);
	int depth = 0, match = 0;

	for (;;) {
		uint32_t tok = be32(p);
		p += 4;
		switch (tok) {
		case FDT_BEGIN_NODE: {
			const char *name = (const char *)p;
			depth++;
			match = (depth == 2 && strprefix_node(name, node));
			p = align4(skip_str(p));
			break;
		}
		case FDT_END_NODE:
			if (match)
				match = 0;
			depth--;
			break;
		case FDT_PROP: {
			uint32_t len = be32(p), nameoff = be32(p + 4);
			uintptr_t val = p + 8;
			if (match && streq((const char *)(strings + nameoff), prop)) {
				if (out_len)
					*out_len = len;
				return val;
			}
			p = align4(val + len);
			break;
		}
		case FDT_NOP:
			break;
		default:
			return 0;
		}
	}
}

int fdt_chosen_u64(uintptr_t fdt, const char *prop, uint64_t *out)
{
	uint32_t len = 0;
	uintptr_t val = fdt_find_prop(fdt, "chosen", prop, &len);
	if (!val)
		return 0;
	if (len == 4) {
		*out = be32(val);
		return 1;
	}
	if (len == 8) {
		*out = ((uint64_t)be32(val) << 32) | be32(val + 4);
		return 1;
	}
	return 0;
}
