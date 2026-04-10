# ==============================================================
# Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2.2 (64-bit)
# Tool Version Limit: 2024.11
# Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
# Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
# 
# ==============================================================
cmake_minimum_required(VERSION 3.15)
project(de_cheb_chaos_uav_plan)
find_package(common)
collector_create (PROJECT_LIB_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}")
collect (PROJECT_LIB_SOURCES xde_cheb_chaos_uav_plan.c)
collect (PROJECT_LIB_SOURCES xde_cheb_chaos_uav_plan_sinit.c)
collect (PROJECT_LIB_SOURCES xde_cheb_chaos_uav_plan_linux.c)
collect (PROJECT_LIB_SOURCES xde_cheb_chaos_uav_plan_g.c)
collector_list (_sources PROJECT_LIB_SOURCES)
collector_create (PROJECT_LIB_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}")
collect (PROJECT_LIB_HEADERS xde_cheb_chaos_uav_plan.h)
collect (PROJECT_LIB_HEADERS xde_cheb_chaos_uav_plan_hw.h)
collector_list (_headers PROJECT_LIB_HEADERS)
file(COPY ${_headers} DESTINATION ${CMAKE_BINARY_DIR}/include)
include_directories(${CMAKE_BINARY_DIR}/include)
add_library(de_cheb_chaos_uav_plan STATIC ${_sources})
set_target_properties(de_cheb_chaos_uav_plan PROPERTIES LINKER_LANGUAGE C)

