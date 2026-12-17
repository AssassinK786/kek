// (C) 2018-2026 by Folkert van Heusden
// Released under MIT license

#include <string>

#include "disk_backend.h"
#if defined(SHRIKE_FI)
#include <LittleFS.h>
#endif
#if defined(ESP32)
#include "esp32.h"
#endif


class disk_backend_esp32 : public disk_backend
{
private:
	const std::string filename;
#if defined(SHRIKE_FI)
	const void *part { nullptr };  // esp_partition_t of the disk image (raw flash partition named like the file)
	fs::File   *const fh { nullptr };
#else
	File32     *const fh { nullptr };
#endif

	void emit_error();

public:
	disk_backend_esp32(const std::string & filename);
	virtual ~disk_backend_esp32();

#if IS_POSIX
	JsonDocument serialize() override;
	static disk_backend_esp32 *deserialize(const JsonVariantConst j);
#endif

	std::string get_identifier() const { return filename; }
	void show_state(console *const cnsl) const override;

	bool begin(const bool dummy) override;

	bool read(const off_t offset, const size_t n, uint8_t *const target, const size_t sector_size) override;
	bool write(const off_t offset, const size_t n, const uint8_t *const from, const size_t sector_size) override;
};
