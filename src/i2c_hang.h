#ifndef ORESAT_FAULT_INJECTION_I2C_H_
#define ORESAT_FAULT_INJECTION_I2C_H_

#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

#define HANG_BIT_MAX 100

struct i2c_hang_state {
	volatile uint32_t scl_counts;
	volatile uint32_t sda_counts;
	volatile uint32_t xfer_bit_counts;
	volatile uint32_t xfer_bits_until_hang_i2c;
	volatile bool hang_it;
	volatile bool pending_reset;
	volatile bool i2c_start;
};

struct i2c_hang_ctx {
	struct gpio_dt_spec scl;
	struct gpio_dt_spec sda;
	struct gpio_dt_spec rst;
	struct gpio_dt_spec led;
	struct gpio_callback scl_cb;
	struct gpio_callback sda_cb;
	struct i2c_hang_state hang_state;
};

int init_i2c_hang_gpios(struct i2c_hang_ctx *);

int reset_hang_state(struct i2c_hang_ctx *);

int hang_i2c_start(struct i2c_hang_ctx *, int16_t);

int hang_i2c_cleanup(struct i2c_hang_ctx *);

void hang_scl_isr(const struct device *, struct gpio_callback *, uint32_t);

void hang_sda_isr(const struct device *, struct gpio_callback *, uint32_t);

int16_t check_hang_args(char **argv);

#endif /* ORESAT_FAULT_INJECTION_I2C_H_ */
