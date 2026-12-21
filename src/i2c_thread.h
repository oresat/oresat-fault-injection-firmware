#include <zephyr/kernel.h>

#ifndef _I2C_THREAD_H
#define _I2C_THREAD_H
enum i2c_fault_cmd {
	I2C_FAULT_HANG_START,
	I2C_FAULT_HANG_RESET,
};

struct i2c_thread_msgq_data {
	enum i2c_fault_cmd cmd;
	int8_t bits_until_hang;
};

extern struct k_msgq i2c_thread_msgq;

#endif // _I2C_THREAD_H
