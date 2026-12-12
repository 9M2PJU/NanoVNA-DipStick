/*
 * Host unit test for PR 5: chprintf.c under __DT_LITE__ (no %q/%F, no double
 * promotion: floats passed as 32-bit patterns via ARG_F).
 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#define CHPRINTF_HOST_TEST
#define __DT_LITE__
#define CHPRINTF_USE_FLOAT 1
#define DIGIT_SEPARATOR '.'
#define S_MICRO "u"
#define S_INFINITY "\x19"
#define vna_isinff(x) isinf(x)
#define MSG_OK 0

typedef int32_t msg_t;
#define _base_sequential_stream_methods \
  void *write; void *read; msg_t (*put)(void *instance, uint8_t b); void *get;
typedef struct { const struct { _base_sequential_stream_methods } *vmt; } BaseSequentialStream;
#define streamPut(ip, b) ((ip)->vmt->put((ip), (b)))

static inline uint32_t vna_f32_bits(float x) { union { float f; uint32_t u; } u = {x}; return u.u; }
#define ARG_F(x) vna_f32_bits(x)

#include "../chprintf.c"

static int fails = 0;
static void expect_str(const char *label, const char *got, const char *want) {
  int ok = strcmp(got, want) == 0;
  printf("  %s %-28s got=\"%s\"%s\n", ok ? "ok  " : "FAIL", label, got, ok ? "" : " (MISMATCH)");
  if (!ok) { printf("       expected=\"%s\"\n", want); fails++; }
}

int main(void) {
  char b[64];
  printf("Unit test: chprintf (__DT_LITE__, ARG_F float32 bits)\n");

  plot_printf(b, sizeof b, "%.2f", ARG_F(1.234f));
  expect_str("%.2f 1.234", b, "1.23");

  plot_printf(b, sizeof b, "%.2f", ARG_F(1.999f));
  expect_str("%.2f rounding carry 1.999", b, "2.00");

  plot_printf(b, sizeof b, "%.3f MHz", ARG_F(14.175f));
  expect_str("%.3f MHz", b, "14.175 MHz");

  plot_printf(b, sizeof b, "%.1f %c j%.1f", ARG_F(52.34f), '-', ARG_F(14.66f));
  expect_str("impedance R - jX", b, "52.3 - j14.7");

  plot_printf(b, sizeof b, "%.0f", ARG_F(124.6f));
  expect_str("%.0f 124.6", b, "125");

  plot_printf(b, sizeof b, "%.2f", ARG_F(-3.456f));
  expect_str("negative float", b, "-3.46");

  plot_printf(b, sizeof b, "%.2f", ARG_F(0.0f));
  expect_str("zero float", b, "0.00");

  plot_printf(b, sizeof b, "%f %f", ARG_F(0.125f), ARG_F(-0.5f));
  expect_str("default precision %f %f", b, "0.125000000 -0.500000000");

  plot_printf(b, sizeof b, "%s  VF %.2f", "RG-58", ARG_F(0.66f));
  expect_str("coax VF", b, "RG-58  VF 0.66");

  plot_printf(b, sizeof b, "Step %d of %u", 2, 3u);
  expect_str("int + uint", b, "Step 2 of 3");

  plot_printf(b, sizeof b, "%.2f", ARG_F(INFINITY));
  expect_str("INFINITY", b, "\x19 ");

  printf("\n%s: %d failure(s)\n", fails ? "FAILED" : "ALL PASSED", fails);
  return fails != 0;
}
