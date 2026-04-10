/******************************************************************************
 * File: File: app_1/src/printers.c
 * Description:
 *   
 *
 * Author: Amos — December 2025
 ******************************************************************************/

#include "printers.h"

// helper to print raw 64-bit word nicely
void print_raw64_hex(u64 w) {
  xil_printf("0x%08x%08x", (u32)(w >> 32), (u32)(w & 0xffffffff));
}

// Add this helper to see the actual bits in memory
void print_double_hex(double d) {
    uint64_t val;
    memcpy(&val, &d, 8);
    xil_printf("%08X%08X", (uint32_t)(val >> 32), (uint32_t)val);
}



void print_header_value(const char *name, DebugSingleFloatPacket *p)
{
    xil_printf("%-18s = ", name);
    print_float_6("", p->fvalue);
    xil_printf("\r\n");
}

// void print_double_as_int(double val) {
//   int integer_part = (int)val;
//   int fractional_part = (int)((val - (double)integer_part) * 1000000.0);

//   // Correct handling for negative values
//   if (fractional_part < 0)
//     fractional_part = -fractional_part;

//   xil_printf("%d.%06d", integer_part, fractional_part);
// }

void print_float(const char *label, float val) {
    long int_part = (long)val;
    long frac_part = (long)((val - int_part) * 10000.0);
    if (frac_part < 0) frac_part = -frac_part;

    // Added a space after the label and a newline at the end
    xil_printf("%s%ld.%04ld", label, int_part, frac_part);
}

void print_float_ln(const char *label, float val) {
    long int_part = (long)val;
    long frac_part = (long)((val - int_part) * 10000.0);
    if (frac_part < 0) frac_part = -frac_part;

    // Added a space after the label and a newline at the end
    xil_printf("%s: %ld.%04ld\r\n", label, int_part, frac_part);
}


void print_float_high_precision(const char *label, double val)
{
    long int_part = (long)val;

    double fractional = val - (double)int_part;

    if (fractional < 0) {
        fractional = -fractional;
    }

    long frac_part = (long)(fractional * 1000000000.0 + 0.5); // 9 digits, rounded

    xil_printf("%s%ld.%09ld", label, int_part, frac_part);
}



void print_float_6(const char *label, float val) {
    long int_part = (long)val;

    // Scale fractional part to 6 digits
    long frac_part = (long)((val - int_part) * 1000000.0f);

    // Fix negative numbers
    if (frac_part < 0)
        frac_part = -frac_part;

    xil_printf("%s%d.%06d", label, int_part, frac_part);
}

void print_value_14(const char *label, double v)
{
    long long int_part = (long long)v;
    double frac = v - (double)int_part;
    if (frac < 0) frac = -frac;

    long long frac_part = (long long)(frac * 1e14 + 0.5);

    xil_printf("%s%lld.%014lld", label, int_part, frac_part);
}

void print_double(const char *label, double val) {
    // 1. Handle negative numbers
    if (val < 0) {
        xil_printf("%s-", label);
        val = -val;
    } else {
        xil_printf("%s", label);
    }

    // 2. Extract integer part using 64-bit long long
    // This handles values much larger than 2 billion (unlike standard long)
    unsigned long long int_part = (unsigned long long)val;

    // 3. Extract fractional part
    double fractional = val - (double)int_part;

    // 4. Convert fractional to a 64-bit integer (10 decimal places)
    // We use 1e10 to ensure we capture .0903981884... accurately
    unsigned long long frac_part = (unsigned long long)(fractional * 10000000000ULL + 0.5);

    // 5. Print the parts
    // %llu is supported by most Xilinx xil_printf versions for 64-bit unsigned
    xil_printf("%llu.%010llu", int_part, frac_part);
}

void print_double_as_int(double val) {
  int integer_part = (int)val;
  int fractional_part = (int)((val - (double)integer_part) * 1000000.0);

  // Correct handling for negative values
  if (fractional_part < 0)
    fractional_part = -fractional_part;

  xil_printf("%d.%06d", integer_part, fractional_part);
}

char* float_to_string(float val)
{
    static char buffer[32];

    long int_part = (long)val;
    long frac_part = (long)((val - int_part) * 10000.0f);

    if (frac_part < 0)
        frac_part = -frac_part;

    // Handle negative numbers properly
    if (val < 0 && int_part == 0)
        snprintf(buffer, sizeof(buffer), "-0.%04ld", frac_part);
    else
        snprintf(buffer, sizeof(buffer), "%ld.%04ld", int_part, frac_part);

    return buffer;
}

char* double_to_string(double val)
{
    static char buffer[64];

    long int_part = (long)val;
    double fractional = val - (double)int_part;

    if (fractional < 0)
        fractional = -fractional;

    long frac_part = (long)(fractional * 1000000000.0 + 0.5);  // 9 digits rounded

    // Handle rounding overflow (e.g., 0.9999999995)
    if (frac_part >= 1000000000) {
        frac_part = 0;
        if (val >= 0)
            int_part += 1;
        else
            int_part -= 1;
    }

    // Handle negative zero properly
    if (val < 0 && int_part == 0)
        snprintf(buffer, sizeof(buffer), "-0.%09ld", frac_part);
    else
        snprintf(buffer, sizeof(buffer), "%ld.%09ld", int_part, frac_part);

    return buffer;
}


// ------------------------------------------------------------