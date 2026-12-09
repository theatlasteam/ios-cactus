#pragma once
#include <stddef.h>
#include <stdint.h>

int fdt_chosen_u64(uintptr_t fdt, const char *prop, uint64_t *out);
uintptr_t fdt_find_prop(uintptr_t fdt, const char *node, const char *prop, uint32_t *out_len);
