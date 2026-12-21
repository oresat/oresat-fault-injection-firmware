#include <zephyr/ztest.h>
#include "i2c_hang.h"
#include "zephyr/ztest_assert.h"
#include "zephyr/ztest_test.h"
#include <assert.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/gpio/gpio_emul.h>

#define LED0_NODE DT_ALIAS(led0)
#define USER_NODE DT_PATH(zephyr_user)

static struct i2c_hang_ctx ctx = {
	.led = GPIO_DT_SPEC_GET(LED0_NODE, gpios),
	.scl = GPIO_DT_SPEC_GET(USER_NODE, scl_gpios),
	.sda = GPIO_DT_SPEC_GET(USER_NODE, sda_gpios),
	.rst = GPIO_DT_SPEC_GET(USER_NODE, reset_gpios),
};

/* Runs before every test, so each one starts from a clean slate */
static void before_each(void *fixture)
{
	ARG_UNUSED(fixture);

	zassert_ok(init_i2c_hang_gpios(&ctx));
	reset_hang_state(&ctx);

	zassert_false(ctx.hang_state.pending_reset);
	zassert_false(ctx.hang_state.hang_it);
	zassert_equal(ctx.hang_state.scl_counts, 0);
	zassert_equal(ctx.hang_state.sda_counts, 0);
	zassert_equal(ctx.hang_state.xfer_bit_counts, 0);
	zassert_true(gpio_emul_output_get_dt(&ctx.rst));
}

/* Both lines high, as on an idle bus */
static void bus_idle(void)
{
	gpio_emul_input_set_dt(&ctx.scl, 1);
	gpio_emul_input_set_dt(&ctx.sda, 1);
}

static void pulse_scl(uint8_t n)
{
	for (uint8_t i = 0; i < n; i++) {
		gpio_emul_input_set_dt(&ctx.scl, 0);
		gpio_emul_input_set_dt(&ctx.scl, 1);
	}
}

static void test_hang(int16_t bits_until_hang, uint8_t pulse_scl_n)
{
	bus_idle();

	// With bits_until_hang == -n, reset should happen on first bit
	// for the first time this is called, second bit on the second call, etc
	// if bits_until_hang == n, reset should happen after n bits
	zassert_ok(hang_i2c_start(&ctx, bits_until_hang));
	zassert_true(gpio_emul_output_get_dt(&ctx.led));

	// i2c_start should not be true until an interrupt is seen on sda (falling)
	// at the same that that scl is high
	zassert_false(ctx.hang_state.i2c_start);
	gpio_emul_input_set_dt(&ctx.sda, 0);
	zassert_true(ctx.hang_state.i2c_start);

	// reset shouldn't happen until n scl pulses occur
	pulse_scl(pulse_scl_n - 1);
	zassert_false(ctx.hang_state.pending_reset);
	zassert_true(gpio_emul_output_get_dt(&ctx.rst));
	pulse_scl(1);
	zassert_true(ctx.hang_state.pending_reset);
	zassert_false(gpio_emul_output_get_dt(&ctx.rst));

	// cleanup should now turn the led off and stop reset from asserting
	hang_i2c_cleanup(&ctx);
	zassert_true(gpio_emul_output_get_dt(&ctx.rst));
	zassert_false(gpio_emul_output_get_dt(&ctx.led));
	zassert_false(ctx.hang_state.pending_reset);
}

ZTEST(i2c_hang_tests, test_no_args)
{
	test_hang(-1, 1);
	test_hang(-1, 2);
}

ZTEST(i2c_hang_tests, test_with_args)
{
	test_hang(10, 10);
}

ZTEST_SUITE(i2c_hang_tests, NULL, NULL, before_each, NULL, NULL);
