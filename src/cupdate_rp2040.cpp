#include "cupdate.h"

#if defined(ARDUINO_ARCH_RP2040)

#include <Arduino.h>
#include <LittleFS.h>
#include <hardware/regs/addressmap.h>
#include <pico_base/pico/ota_command.h>

extern uint8_t _FS_start;
extern uint8_t _FS_end;

namespace {

constexpr const char *kStagingFilename = "firmware.bin";
constexpr const char *kNoError = "";
constexpr const char *kAlreadyRunningError = "update already running";
constexpr const char *kFilesystemError = "filesystem mount failed";
constexpr const char *kOpenFileError = "unable to open staging file";
constexpr const char *kOpenCommandFileError = "unable to open ota command file";
constexpr const char *kSpaceError = "not enough space";
constexpr const char *kWriteError = "write failed";
constexpr const char *kNoDataError = "no data supplied";
constexpr const char *kIncompleteError = "incomplete update";
constexpr const char *kCommitError = "failed to commit ota command";

File s_update_file;
size_t s_expected_size = 0;
size_t s_written_size = 0;
bool s_update_running = false;
bool s_size_known = false;
const char *s_error = kNoError;

void cupdate_clear_state(void) {
	s_update_file.close();
	s_update_file = File();
	s_expected_size = 0;
	s_written_size = 0;
	s_update_running = false;
	s_size_known = false;
}

void cupdate_fail(const char *error, bool remove_staging_file) {
	s_error = error;
	if (s_update_file) {
		s_update_file.close();
	}
	if (remove_staging_file) {
		LittleFS.remove(kStagingFilename);
	}
	s_update_file = File();
	s_expected_size = 0;
	s_written_size = 0;
	s_update_running = false;
	s_size_known = false;
}

uint32_t cupdate_crc32(const void *data, size_t length) {
	uint32_t crc = 0xffffffffu;
	const uint8_t *bytes = reinterpret_cast<const uint8_t *>(data);

	for (size_t i = 0; i < length; ++i) {
		crc ^= bytes[i];
		for (int bit = 0; bit < 8; ++bit) {
			if ((crc & 1u) != 0u) {
				crc = (crc >> 1) ^ 0xedb88320u;
			} else {
				crc >>= 1;
			}
		}
	}

	return ~crc;
}

bool cupdate_commit_staged_firmware(void) {
	OTACmdPage page = {};
	memcpy(page.sign, "Pico OTA", sizeof(page.sign));
	page.count = 1;
	page.cmd[0].command = _OTA_WRITE;
	strncpy(page.cmd[0].write.filename, kStagingFilename,
	        sizeof(page.cmd[0].write.filename) - 1);
	page.cmd[0].write.fileOffset = 0;
	page.cmd[0].write.fileLength = static_cast<uint32_t>(s_written_size);
	page.cmd[0].write.flashAddress = XIP_BASE;
	page.crc32 = cupdate_crc32(&page, offsetof(OTACmdPage, crc32));

	File command_file = LittleFS.open(_OTA_COMMAND_FILE, "w");
	if (!command_file) {
		s_error = kOpenCommandFileError;
		return false;
	}

	const size_t written = command_file.write(
	    reinterpret_cast<const uint8_t *>(&page), sizeof(page));
	command_file.close();
	if (written != sizeof(page)) {
		s_error = kCommitError;
		return false;
	}

	return true;
}

} // namespace

bool cupdate_begin(size_t size) {
	if (s_update_running) {
		s_error = kAlreadyRunningError;
		return false;
	}

	const uint32_t max_size = cupdate_get_max_size();
	if (max_size == 0) {
		s_error = kSpaceError;
		return false;
	}

	const size_t update_size = size == 0 ? max_size : size;
	if (update_size > max_size) {
		s_error = kSpaceError;
		return false;
	}

	if (!LittleFS.begin()) {
		s_error = kFilesystemError;
		return false;
	}

	LittleFS.remove(kStagingFilename);
	s_update_file = LittleFS.open(kStagingFilename, "w+");
	if (!s_update_file) {
		s_error = kOpenFileError;
		return false;
	}

	s_expected_size = update_size;
	s_written_size = 0;
	s_update_running = true;
	s_size_known = size != 0;
	s_error = kNoError;
	return true;
}

size_t cupdate_write(const uint8_t *data, size_t length) {
	if (!s_update_running || !s_update_file || data == NULL || length == 0) {
		return 0;
	}

	if (s_written_size + length > s_expected_size) {
		cupdate_fail(kSpaceError, true);
		return 0;
	}

	const size_t written = s_update_file.write(data, length);
	s_written_size += written;
	if (written != length) {
		cupdate_fail(kWriteError, true);
	}

	return written;
}

bool cupdate_end(bool even_if_remaining) {
	if (!s_update_running) {
		s_error = kNoDataError;
		return false;
	}

	if (s_written_size == 0) {
		cupdate_fail(kNoDataError, true);
		return false;
	}

	if (!even_if_remaining && s_size_known && s_written_size != s_expected_size) {
		cupdate_fail(kIncompleteError, true);
		return false;
	}

	s_update_file.close();

	if (!cupdate_commit_staged_firmware()) {
		cupdate_fail(s_error[0] != '\0' ? s_error : kCommitError, true);
		return false;
	}

	cupdate_clear_state();
	s_error = kNoError;
	return true;
}

void cupdate_abort(void) {
	cupdate_clear_state();
	LittleFS.remove(kStagingFilename);
	s_error = kNoError;
}

void cupdate_restart(void) {
	rp2040.reboot();
}

uint32_t cupdate_get_max_size(void) {
	const uintptr_t fs_start = reinterpret_cast<uintptr_t>(&_FS_start);
	const uintptr_t fs_end = reinterpret_cast<uintptr_t>(&_FS_end);
	if (fs_end <= fs_start) {
		return 0;
	}

	return static_cast<uint32_t>(fs_end - fs_start);
}

const char *cupdate_error_string(void) {
	return s_error;
}

#endif
