#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

bool cupdate_begin(size_t size);
size_t cupdate_write(const uint8_t *data, size_t length);
bool cupdate_end(bool even_if_remaining);
void cupdate_abort(void);
void cupdate_restart(void);
uint32_t cupdate_get_max_size(void);

const char *cupdate_error_string(void);

#ifdef __cplusplus
}
#endif
