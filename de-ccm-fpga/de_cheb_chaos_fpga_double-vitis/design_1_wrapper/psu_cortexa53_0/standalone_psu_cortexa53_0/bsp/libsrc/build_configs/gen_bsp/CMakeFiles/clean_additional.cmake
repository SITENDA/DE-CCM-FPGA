# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/diskio.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/ff.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/ffconf.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/sleep.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/xilffs.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/xilffs_config.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/xiltimer.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/include/xtimer_config.h"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/lib/libxilffs.a"
  "/home/amos/sw_comparables/vitis/de_cheb_chaos_fpga_double-vitis/design_1_wrapper/psu_cortexa53_0/standalone_psu_cortexa53_0/bsp/lib/libxiltimer.a"
  )
endif()
