#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/__assert.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include "i2c_hang.h"
#include "zephyr/sys/util_macro.h"
#include <limits.h>
#include <stdlib.h>

LOG_MODULE_REGISTER(i2c_hang, LOG_LEVEL_DBG);

int16_t check_hang_args(char **argv)
{
	char *end;
	long ret = strtol(argv[1], &end, 10);
	if (end == argv[1] || *end != '\0' || ret > HANG_BIT_MAX) {
		return -EINVAL;
	}
	return (int16_t)ret;
}

void hang_scl_isr(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	// The callback struct lives inside the ctx struct, so we can do pointer arithmetic
	// with CONTAINER_OF to get a reference to the ctx struct, and thereby manipulate state
	struct i2c_hang_ctx *ctx = CONTAINER_OF(cb, struct i2c_hang_ctx, scl_cb);
	struct i2c_hang_state *hang_state = &ctx->hang_state;

	++hang_state->scl_counts;

	if (hang_state->pending_reset || !hang_state->hang_it) {
		return;
	}

	if (hang_state->i2c_start) {
		if (++hang_state->xfer_bit_counts >= hang_state->xfer_bits_until_hang_i2c) {
			hang_state->hang_it = false;
			hang_state->pending_reset = true;
			hang_state->i2c_start = false;
			hang_state->xfer_bit_counts = 0;
			gpio_pin_set_dt(&ctx->rst, 0); // reset the target!
		}
	}
}

void hang_sda_isr(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	// The callback struct lives inside the ctx struct, so we can do pointer arithmetic
	// with CONTAINER_OF to get a reference to the ctx struct, and thereby manipulate state
	struct i2c_hang_ctx *ctx = CONTAINER_OF(cb, struct i2c_hang_ctx, sda_cb);
	struct i2c_hang_state *hang_state = &ctx->hang_state;

	++hang_state->sda_counts;

	if (hang_state->pending_reset || !hang_state->hang_it) {
		return;
	}

	if (!gpio_pin_get_dt(&ctx->sda) && gpio_pin_get_dt(&ctx->scl)) { // START condition
		hang_state->i2c_start = true;
	}
}

int init_i2c_hang_gpios(struct i2c_hang_ctx *ctx)
{
	int ret = 0;
	if (!gpio_is_ready_dt(&ctx->scl) || !gpio_is_ready_dt(&ctx->sda) ||
	    !gpio_is_ready_dt(&ctx->rst) || !gpio_is_ready_dt(&ctx->led)) {
		LOG_ERR("gpios not ready");
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&ctx->led, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		LOG_ERR("Error %d: failed to configure %s pin %d\n",
			ret,
			ctx->led.port->name,
			ctx->led.pin);
		return ret;
	}

	ret = gpio_pin_configure_dt(&ctx->scl, (GPIO_INPUT | GPIO_PULL_UP));
	if (ret != 0) {
		LOG_ERR("Error %d: failed to configure %s pin %d\n",
			ret,
			ctx->scl.port->name,
			ctx->scl.pin);
		return ret;
	}

	ret = gpio_pin_configure_dt(&ctx->sda, (GPIO_INPUT | GPIO_PULL_UP));
	if (ret != 0) {
		LOG_ERR("Error %d: failed to configure %s pin %d\n",
			ret,
			ctx->sda.port->name,
			ctx->sda.pin);
		return ret;
	}

	ret = gpio_pin_configure_dt(&ctx->rst, GPIO_OUTPUT_ACTIVE);
	if (ret != 0) {
		LOG_ERR("Error %d: failed to configure %s pin %d\n",
			ret,
			ctx->rst.port->name,
			ctx->rst.pin);
		return ret;
	}

	gpio_init_callback(&ctx->scl_cb, hang_scl_isr, BIT(ctx->scl.pin));
	gpio_init_callback(&ctx->sda_cb, hang_sda_isr, BIT(ctx->sda.pin));
	gpio_add_callback(ctx->scl.port, &ctx->scl_cb);
	gpio_add_callback(ctx->sda.port, &ctx->sda_cb);

	ret = gpio_pin_interrupt_configure_dt(&ctx->scl, GPIO_INT_EDGE_RISING);
	if (ret) {
		return ret;
	}

	ret = gpio_pin_interrupt_configure_dt(&ctx->sda, GPIO_INT_EDGE_FALLING);
	if (ret) {
		return ret;
	}

	return ret;
}

int reset_hang_state(struct i2c_hang_ctx *ctx)
{
	struct i2c_hang_state *hang_state = &ctx->hang_state;
	hang_state->hang_it = false;
	hang_state->pending_reset = false;
	hang_state->i2c_start = false;
	hang_state->scl_counts = 0;
	hang_state->sda_counts = 0;
	hang_state->xfer_bits_until_hang_i2c = 0;
	hang_state->xfer_bit_counts = 0;

	gpio_pin_set_dt(&ctx->rst, 1);

	return 0;
}

int hang_i2c_start(struct i2c_hang_ctx *ctx, int16_t bits_until_hang)
{
	struct i2c_hang_state *hang_state = &ctx->hang_state;
	if (bits_until_hang < 0) {
		// advance the number of bits before the reset will happen
		hang_state->xfer_bits_until_hang_i2c++;
		LOG_INF("Incremented bits until hang: %d", hang_state->xfer_bits_until_hang_i2c);
		if (hang_state->xfer_bits_until_hang_i2c > HANG_BIT_MAX) {
			hang_state->xfer_bits_until_hang_i2c = 0;
		}
	} else {
		hang_state->xfer_bits_until_hang_i2c = bits_until_hang;
		LOG_INF("Set bits bits_until_hang to %d", hang_state->xfer_bits_until_hang_i2c);
	}
	// tell the ISRs to do their thing
	LOG_INF("Starting bus hang sequence on SCL %d...\n", hang_state->xfer_bits_until_hang_i2c);
	gpio_pin_set_dt(&ctx->led, 1);
	hang_state->hang_it = true;
	return 0;
}

int hang_i2c_cleanup(struct i2c_hang_ctx *ctx)
{
	struct i2c_hang_state *hang_state = &ctx->hang_state;

	if (hang_state->pending_reset) {
		k_msleep(50); // give the target time to finish resetting
		gpio_pin_set_dt(&ctx->rst, 1);
		gpio_pin_set_dt(&ctx->led, 0);
		hang_state->pending_reset = false;
		LOG_INF(" Reset complete.\nBus hung at SCL count %d; total SCLs: %d, SDAs: "
			"%d.\n",
			hang_state->xfer_bits_until_hang_i2c,
			hang_state->scl_counts,
			hang_state->sda_counts);
	}

	return 0;
}
