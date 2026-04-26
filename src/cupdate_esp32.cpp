#include "cupdate.h"

#if defined(ARDUINO_ARCH_ESP32)

#include <Update.h>
#include <esp_system.h>
#include <esp_ota_ops.h>

bool cupdate_begin(size_t size) {
	size_t update_size = size != 0 ? size : UPDATE_SIZE_UNKNOWN;
	return Update.begin(update_size, U_FLASH);
}

size_t cupdate_write(const uint8_t *data, size_t length) {
	if (data == NULL || length == 0) {
		return 0;
	}

	return Update.write(const_cast<uint8_t *>(data), length);
}

bool cupdate_end(bool even_if_remaining) {
	return Update.end(even_if_remaining);
}

void cupdate_abort(void) {
	Update.abort();
}

void cupdate_restart(void) {
	esp_restart();
}

uint32_t cupdate_get_max_size(void) {
    const esp_partition_t *_partition = esp_ota_get_next_update_partition(NULL);
    if (!_partition) {
      return 0;
    }

    return _partition->size;
}


const char *cupdate_error_string(void) {
	return Update.errorString();
}

#endif
