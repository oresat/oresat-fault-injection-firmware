#include <limits.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/__assert.h>

#include "i2c_hang.h"
#include "i2c_thread.h"
#include "zephyr/sys/util_macro.h"

#define STACKSIZE 1024
#define PRIORITY 6

LOG_MODULE_REGISTER(i2c_thread, LOG_LEVEL_DBG);

K_MSGQ_DEFINE_TYPE(i2c_thread_msgq, struct i2c_thread_msgq_data, 10);

#define LED0_NODE DT_ALIAS(led0)
#define USER_NODE DT_PATH(zephyr_user)

static struct i2c_hang_ctx hang_ctx = {
    .led = GPIO_DT_SPEC_GET(LED0_NODE, gpios),
    .scl = GPIO_DT_SPEC_GET(USER_NODE, scl_gpios),
    .sda = GPIO_DT_SPEC_GET(USER_NODE, sda_gpios),
    .rst = GPIO_DT_SPEC_GET(USER_NODE, reset_gpios),
};

static void handle_i2c(void *p1, void *p2, void *p3) {
  ARGS_UNUSED(p1, p2, p3);

  if (init_i2c_hang_gpios(&hang_ctx) != 0) {
    LOG_ERR("Failed to initialize i2c GPIOS");
    k_panic();
  }

  LOG_DBG("Entering i2c thread loop");
  while (1) {
    struct i2c_thread_msgq_data msg_data;

    if (k_msgq_get(&i2c_thread_msgq, &msg_data, K_MSEC(10)) != -EAGAIN) {
      switch (msg_data.cmd) {

      case I2C_FAULT_HANG_START:
        hang_i2c_start(&hang_ctx, msg_data.bits_until_hang);
        break;

      case I2C_FAULT_HANG_RESET:
        reset_hang_state(&hang_ctx);
        break;
      }
    }

    hang_i2c_cleanup(&hang_ctx);
  }
}

K_THREAD_DEFINE(i2c_faulter_id, STACKSIZE, handle_i2c, NULL, NULL, NULL,
                PRIORITY, 0, 0);
