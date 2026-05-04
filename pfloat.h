/*
 * SPDX-FileCopyrightText: 2026 Nathan Williams <nathanwilliams@utexas.edu>
 *
 * SPDX-License-Identifier: MPL-2.0
 */

/*
This library allows you to parameterize floating point numbers with specific
exponent and precision values.
*/
#ifndef PFLOAT_H
#define PFLOAT_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  PF_ROUND_TO_NEAREST_TIES_TO_EVEN,
  PF_ROUND_ZERO,
  PF_ROUND_DOWN,
  PF_ROUND_UP,
  PF_ROUND__MAX
} rounding_mode_e;

const char* const rounding_mode_names[PF_ROUND__MAX] = {
  "PF_ROUND_TO_NEAREST_TIES_TO_EVEN",
  "PF_ROUND_ZERO",
  "PF_ROUND_DOWN",
  "PF_ROUND_UP"
};

#include <stdint.h>
typedef struct {
  union {
    uint32_t bits; //
    uint8_t* ptr;
  } data;
  unsigned p, q;
  rounding_mode_e rmode;
} pfloat_t;
// If the p and q values are too large to be represented in a uint64_t, we will
// operate on heap memory.

pfloat_t pfloat_create(unsigned q, unsigned p);
int pfloat_set_exp(pfloat_t *f, unsigned q);
int pfloat_set_precision(pfloat_t *f, unsigned p);
uint8_t pfloat_eq(pfloat_t a, pfloat_t b);
pfloat_t pfloat_multiply(pfloat_t a, pfloat_t b);
uint8_t pfloat_is_nan(pfloat_t f);
uint8_t pfloat_is_zero(pfloat_t f);
int pfloat_set_rounding_mode(pfloat_t *f, rounding_mode_e rmode);

#ifdef __cplusplus
}
#endif
#endif // PFLOAT_H
