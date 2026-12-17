// (C) 2018-2026 by Folkert van Heusden
// Released under MIT license

#include "gen.h"
#include <fcntl.h>
#include <unistd.h>

#include "disk_backend_esp32.h"
#if defined(SHRIKE_FI)
#include <esp_partition.h>
#include <cstring>
#define PART(x) reinterpret_cast<const esp_partition_t *>(x)
#endif
#include "error.h"
#include "log.h"

#define RETRY_COUNT 4
bool init_sd();

#if !defined(TEENSY4_1) && !defined(BUILD_FOR_PICO2W)
extern SdFs SDinstance;
#endif

disk_backend_esp32::disk_backend_esp32(const std::string & filename) :
	filename(filename),
#if defined(SHRIKE_FI)
	fh(new fs::File())
#else
	fh(new File32())
#endif
{
}

disk_backend_esp32::~disk_backend_esp32()
{
	fh->close();

	delete fh;
}

FLASHMEM void disk_backend_esp32::show_state(console *const cnsl) const
{
	cnsl->put_string_lf("identifier: " + get_identifier());
	#if defined(SHRIKE_FI)
	cnsl->put_string_lf("raw flash partition");
#else
	cnsl->put_string_lf(format("offset: %u", fh->curPosition()));
#endif
}

#if IS_POSIX
JsonDocument disk_backend_esp32::serialize()
{
	JsonDocument j;
	j["disk-backend-type"] = "esp32";
        j["overlay"] = serialize_overlay();
        // TODO store checksum of backend
        j["filename"] = filename;
	return j;
}

disk_backend_esp32 *disk_backend_esp32::deserialize(const JsonVariantConst j)
{
	// TODO verify checksum of backend
	return new disk_backend_esp32(j["file"].as<std::string>());
}
#endif

void disk_backend_esp32::emit_error()
{
#if !defined(TEENSY4_1) && !defined(BUILD_FOR_PICO2W)
	DOLOG(log_ss::LS_DISK, "SdFat error: %d/%d", SDinstance.sdErrorCode(), SDinstance.sdErrorData());
#endif
}

bool disk_backend_esp32::begin(const bool dummy)
{
#if defined(SHRIKE_FI)
	part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, filename.c_str());
	if (!part) {
#else
	if (!fh->open(filename.c_str(), O_RDWR)) {
#endif
		DOLOG(log_ss::LS_DISK, "rk05: cannot open \"%s\"", filename.c_str());
		emit_error();

		return false;
	}

	return true;
}

bool disk_backend_esp32::read(const off_t offset, const size_t n, uint8_t *const target, const size_t sector_size)
{
	DOLOG(log_ss::LS_DISK, "disk_backend_esp32::read: read %" PRIzu " bytes from offset %" PRIzu "", n, offset);
#if defined(SHRIKE_FI)
	if (offset + n > PART(part)->size) return false;
	return esp_partition_read(PART(part), offset, target, n) == ESP_OK;
#endif

	if (!fh->seek(offset)) {
		DOLOG(log_ss::LS_DISK, "seek error");
		emit_error();
		return false;
	}

	yield();

	for(int i=0; i<RETRY_COUNT; i++) {
		ssize_t rc = fh->read(target, n);
		if (size_t(rc) == n)
			break;
		DOLOG(log_ss::LS_DISK, "%d] fread error: %02x (%" PRIzd "/%" PRIzu ")", i, 0, rc, n);
		emit_error();
#if !defined(SHRIKE_FI)
		if (!init_sd())
			DOLOG(log_ss::LS_DISK, "(re-)init SD failed");
#endif
		yield();
	}

	return true;
}

bool disk_backend_esp32::write(const off_t offset, const size_t n, const uint8_t *const from, const size_t sector_size)
{
	DOLOG(log_ss::LS_DISK, "disk_backend_esp32::write: write %" PRIzu " bytes to offset %" PRIzu "", n, offset);
#if defined(SHRIKE_FI)
	{
		// read-modify-erase-write per 4 kB flash sector
		static uint8_t sec[4096];
		size_t done = 0;
		if (offset + n > PART(part)->size) return false;
		while (done < n) {
			size_t o = offset + done, base = o & ~size_t(4095), in = o - base, cnt = std::min(n - done, size_t(4096) - in);
			if (esp_partition_read(PART(part), base, sec, 4096) != ESP_OK) return false;
			if (memcmp(sec + in, from + done, cnt) != 0) {
				memcpy(sec + in, from + done, cnt);
				if (esp_partition_erase_range(PART(part), base, 4096) != ESP_OK) return false;
				if (esp_partition_write(PART(part), base, sec, 4096) != ESP_OK) return false;
			}
			done += cnt;
		}
		return true;
	}
#endif

	if (!fh->seek(offset)) {
		DOLOG(log_ss::LS_DISK, "seek error");
		emit_error();
		return false;
	}

	yield();

	for(int i=0; i<RETRY_COUNT; i++) {
		ssize_t rc = fh->write(from, n);
		if (size_t(rc) == n)
			break;
		DOLOG(log_ss::LS_DISK, "%d] fwrite error %02x (%" PRIzd "/%" PRIzu ")", i, 0, rc, n);
		emit_error();
#if !defined(SHRIKE_FI)
		if (!init_sd())
			DOLOG(log_ss::LS_DISK, "(re-)init SD failed");
#endif
		yield();
	}

	return true;
}
