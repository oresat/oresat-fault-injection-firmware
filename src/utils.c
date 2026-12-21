#include <zephyr/drivers/hwinfo.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(oresat_fault_injection);

void dump_hwinfo(void)
{
	uint8_t hwid[32] = {0};
	uint32_t reset_cause;
	int reset_cause_ret;
	int hwid_len;

	hwid_len = hwinfo_get_device_id(hwid, sizeof(hwid)); // returns size of the device id
	reset_cause_ret = hwinfo_get_reset_cause(&reset_cause);
	if (!reset_cause_ret) {
		hwinfo_clear_reset_cause();
	}

	if (hwid_len < 0) {
		LOG_ERR("    Chip     HWID: UNNKOWN (%d)", hwid_len);
	} else {
		LOG_HEXDUMP_INF(hwid, hwid_len, "    Chip     HWID: ");
	}
	if (reset_cause_ret < 0) {
		LOG_ERR("      Reset Cause: UNKNOWN (%d)", reset_cause_ret);
	} else {
		LOG_INF("      Reset Cause: 0x%08x", reset_cause);
	}
}
