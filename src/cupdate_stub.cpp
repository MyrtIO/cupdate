#include "cupdate.h"

#if !defined(ARDUINO_ARCH_ESP32) && !defined(ARDUINO_ARCH_RP2040)

static const char *unsupported_error = "unsupported platform";

bool cupdate_begin(size_t size) {
	(void)size;
	return false;
}

size_t cupdate_write(const uint8_t *data, size_t length) {
	(void)data;
	(void)length;
	return 0;
}

bool cupdate_end(bool even_if_remaining) {
	(void)even_if_remaining;
	return false;
}

void cupdate_abort(void) {
}

void cupdate_restart(void) {
}


const char *cupdate_error_string(void) {
	return unsupported_error;
}

#endif
