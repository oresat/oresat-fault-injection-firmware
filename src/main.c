#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/logging/log.h>
#include "utils.h"
#include "i2c_thread.h"
#include "i2c_hang.h"
#include <stdint.h>
#include <stdlib.h>
#include <zephyr/version.h>
#include <zephyr/app_version.h>
#include <zephyr/shell/shell.h>

LOG_MODULE_REGISTER(oresat_fault_injection, LOG_LEVEL_DBG);

static int dispatch_i2c_hang_start(const struct shell *sh, size_t argc, char **argv)
{
	struct i2c_thread_msgq_data msg_data;
	msg_data.cmd = I2C_FAULT_HANG_START;
	int16_t bits_until_hang = -1;

	if (argc > 1) {
		bits_until_hang = check_hang_args(argv);
		if (bits_until_hang == -EINVAL) {
			shell_error(sh,
				    "Unexpected arg passed to hang. Expected 8 bit int <= %u",
				    HANG_BIT_MAX);
			return -EINVAL;
		}
	}

	msg_data.bits_until_hang = (int8_t)bits_until_hang;
	int ret = k_msgq_put(&i2c_thread_msgq, &msg_data, K_NO_WAIT);

	if (ret != 0) {
		shell_error(sh, "Failed to enqueue I2C hang start (%d)", ret);
		return ret;
	}

	return 0;
}

static int dispatch_i2c_hang_reset(const struct shell *sh, size_t argc, char **argv)
{
	struct i2c_thread_msgq_data msg_data;
	msg_data.cmd = I2C_FAULT_HANG_RESET;
	int ret = k_msgq_put(&i2c_thread_msgq, &msg_data, K_NO_WAIT);
	if (ret != 0) {
		shell_error(sh, "Failed to enqueue I2C hang stop (%d)", ret);
		return ret;
	}

	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(
	hang_subcmds,
	SHELL_CMD_ARG(start, NULL, "Start i2c hang fault", dispatch_i2c_hang_start, 1, 1),
	SHELL_CMD_ARG(reset, NULL, "Reset i2c bus hang routine", dispatch_i2c_hang_reset, 1, 0),
	SHELL_SUBCMD_SET_END);

SHELL_STATIC_SUBCMD_SET_CREATE(
	fault_i2c_subcmds,
	SHELL_CMD_ARG(hang, &hang_subcmds, "Inject I2C bus hang", NULL, 1, 0),
	SHELL_SUBCMD_SET_END);

SHELL_STATIC_SUBCMD_SET_CREATE(
	fault_subcmds,
	SHELL_CMD(i2c, &fault_i2c_subcmds, "Inject i2c related faults", NULL),
	SHELL_SUBCMD_SET_END);

SHELL_CMD_REGISTER(fault, &fault_subcmds, "Fault injection commands", NULL);

int main(void)
{
	LOG_INF("Oresat Fault Injection App");
	LOG_INF("   Oresat   Board: %s", CONFIG_BOARD_TARGET);
	dump_hwinfo();
	LOG_INF("   App    Version: %s", APP_VERSION_STRING);
	LOG_INF("   Zephyr Version: %s", KERNEL_VERSION_STRING);

	return 0;
}
