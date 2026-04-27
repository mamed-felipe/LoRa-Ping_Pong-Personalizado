cmake_minimum_required(VERSION 3.13.1)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(lora_msg_custom)

target_sources(app PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/app_lora_msg.c
)

zephyr_include_directories(
  ${CMAKE_CURRENT_SOURCE_DIR}/src

  ${WEST_TOPDIR}/application/subsys/usp

  ${ZEPHYR_USP_MODULE_DIR}
  ${ZEPHYR_USP_MODULE_DIR}/examples/smtc_sw_platform

  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/smtc_rac_api
  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/smtc_rac
  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/smtc_modem_hal
  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/radio_planner/src
  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/smtc_ral/src
  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/smtc_ralf/src
  ${ZEPHYR_USP_MODULE_DIR}/smtc_rac_lib/radio_drivers/lr20xx_driver/inc
)