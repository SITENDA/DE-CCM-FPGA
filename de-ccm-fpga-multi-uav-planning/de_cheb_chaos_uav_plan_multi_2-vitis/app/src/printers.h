/******************************************************************************
 * File: File: app_1/src/printers.h
 * Description:
 *   
 *
 * Author: Amos Sitenda — January 2026
 ******************************************************************************/
#ifndef PRINTERS_H
#define PRINTERS_H

#include <xil_printf.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/_intsup.h>

#include "packet_definitions.h"

void print_raw64_hex(u64 w);
void print_header_value(const char *name, DebugSingleFloatPacket *p);
void print_double_as_int(double val);
void print_float(const char *label, float val);
void print_float_ln(const char *label, float val);
void print_float_high_precision(const char *label, double val);
void print_float_6(const char *label, float val);
void print_value_14(const char *label, double v);
void print_double_hex(double d);
void print_double(const char *label, double val);
void print_double_as_int(double val);
char* float_to_string(float val);
char* double_to_string(double val);

#endif //   PRINTERS_H
