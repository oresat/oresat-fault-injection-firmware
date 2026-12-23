cmake_minimum_required(VERSION 3.28.0)

cmake_path(SET APP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

list(APPEND BOARD_ROOT ${APP_ROOT})
list(APPEND EXTRA_DTC_OVERLAY_FILE ${APP_ROOT}/boards/native_sim.overlay)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(integration_test)

target_include_directories(app PRIVATE
  ${APP_ROOT}/src
)

target_sources(app PRIVATE
  src/main.c
  ${APP_ROOT}/src/i2c_hang.c
)
