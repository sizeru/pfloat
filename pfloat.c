/*
 * SPDX-FileCopyrightText: 2026 Nathan Williams <nathanwilliams@utexas.edu>
 *
 * SPDX-License-Identifier: MPL-2.0
 */

#include "pfloat.h"
#include <assert.h>
#include <err.h>
#include <stdio.h>
#include <stdlib.h>

#define PFLOAT_MAX_BITS 32U
#define u64 uint64_t
#define s64 int64_t
#define u8 uint8_t

s64 min(s64 a, s64 b) {
  return a < b ? a : b;
}

pfloat_t pfloat_create(unsigned q, unsigned p) {
  if (p + q > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE,
        "PFloats larger than %d bits not supported yet. (User requested p:%u + "
        "q:%u = %u)",
        PFLOAT_MAX_BITS, p, q, p + q);
  }
  pfloat_t pf = {
      .data = {0}, .p = p, .q = q, .rmode = PF_ROUND_TO_NEAREST_TIES_TO_EVEN};
  return pf;
}

int pfloat_set_rounding_mode(pfloat_t *f, rounding_mode_e rmode) {
  // printf("pfloat rounding mode set to: %d (%s)\n", rmode, rounding_mode_names[rmode]);
  f->rmode = rmode;
  return 0;
}

int pfloat_set_exp(pfloat_t *f, unsigned q) {
  if ((f->p + q) > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE,
        "PFloats larger than %d bits not supported yet. (User requested p:%u + "
        "q:%u = %u)",
        PFLOAT_MAX_BITS, f->p, q, f->p + q);
  }
  f->q = q;
  return 0;
}

int pfloat_set_precision(pfloat_t *f, unsigned p) {
  if ((p + f->q) > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE,
        "PFloats larger than %d bits not supported yet. (User requested p:%u + "
        "q:%u = %u)",
        PFLOAT_MAX_BITS, p, f->q, p + f->q);
  }
  f->p = p;
  return 0;
}

u64 get_significand(pfloat_t f) {
  if (f.p + f.q > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE, "Pfloat doesn't support large floats");
  }
  const u64 mantissa_mask = (1UL << (f.p - 1)) - 1;
  const u64 q_mask = (1UL << f.q) - 1;
  u64 sig = (f.data.bits & mantissa_mask) |
            (((f.data.bits >> (f.p - 1)) & q_mask ? 1UL : 0UL) << (f.p - 1));
  // printf("f.data.bits -> sig: %x -> %lx\n", f.data.bits, sig);
  return sig;
}

u64 get_bits(u64 input, unsigned end, unsigned start) {
  return (input >> start) & ((1UL << (end - start + 1)) - 1);
}

s64 get_exp(pfloat_t f) {
  if (f.p + f.q > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE, "Pfloat doesn't large floats");
  }
  const s64 Bias = (1UL << (f.q - 1)) - 1;
  u64 q_bits = get_bits(f.data.bits, f.p + f.q - 2, f.p - 1);
  // printf("f.p: %d, f.q: %d, q_bits: %lx\n", f.p, f.q, q_bits);
  return q_bits - Bias + (q_bits == 0);
}

unsigned clz(u64 reg, unsigned size) {
  unsigned count = 0;
  for (unsigned i = size - 1; i != 0; i--) {
    if ((reg >> i) & 1UL) {
      break;
    } else {
      count += 1;
    }
  }
  return count;
}

u8 pfloat_is_nan(pfloat_t f) {
  if (f.p + f.q > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE, "Pfloat doesn't large floats");
  }
  u64 const q_mask = (((1UL << f.q) - 1) << (f.p - 1));
  u64 q_bits = f.data.bits & q_mask;
  u64 p_bits = f.data.bits & ((1UL << (f.p - 1)) - 1);
  return q_bits == q_mask && p_bits;
}

u8 pfloat_is_inf(pfloat_t f) {
  if (f.p + f.q > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE, "Pfloat doesn't large floats");
  }
  u64 const q_mask = (((1UL << f.q) - 1) << (f.p - 1));
  u64 q_bits = f.data.bits & q_mask;
  return q_bits == q_mask;
}

u8 pfloat_is_zero(pfloat_t f) {
  if (f.p + f.q > PFLOAT_MAX_BITS) {
    err(EXIT_FAILURE, "Pfloat doesn't large floats");
  }
  u64 const qp_mask = (1UL << (f.p + f.q - 1)) - 1;
  return (f.data.bits & qp_mask) == 0;
}

u8 pfloat_eq(pfloat_t a, pfloat_t b) {
  // TODO: Add asserts here
  return !pfloat_is_nan(a) && !pfloat_is_nan(b) && a.data.bits == b.data.bits;
}

pfloat_t pfloat_multiply(pfloat_t a, pfloat_t b) {
  if (a.p != b.p || a.q != b.q) {
    err(EXIT_FAILURE, "PFloats must multiply have same parameters");
  }
  const unsigned P = a.p;
  const unsigned Q = a.q;
  const rounding_mode_e RMode = a.rmode;

  if (a.p + a.q < PFLOAT_MAX_BITS && b.p + b.q < PFLOAT_MAX_BITS) {
    unsigned sign = get_bits(a.data.bits, P + Q - 1, P + Q - 1) ^
                    get_bits(b.data.bits, P + Q - 1, P + Q - 1);

    // Multiply, normalizing both significands. Normalizing moves the decimal
    // point right, and decreases the exponent.
    u64 raw_sig_a = get_significand(a);
    u64 raw_sig_b = get_significand(b);
    unsigned a_exp_bias = clz(raw_sig_a, P);
    unsigned b_exp_bias = clz(raw_sig_b, P);
    u64 sig_a = raw_sig_a << a_exp_bias;
    u64 sig_b = raw_sig_b << b_exp_bias;
    int exp_bias = -a_exp_bias -b_exp_bias;
    u64 product = sig_a * sig_b;
    // printf("sig_a: %lx, sig_b: %lx, product: %lx\n", sig_a, sig_b, product);

    // Check if we carried. A carry requires normalization post- multiplication,
    // which moves the decimal point left, and increases the exponent.
    u8 carry = get_bits(product, 2 * P - 1, 2 * P - 1);

    // Sum the exponents
    const s64 Bias = (1UL << (Q - 1)) - 1;
    const s64 MaxExp = (1UL << Q) - 2 - Bias;
    const s64 MinExp = -Bias + 1;
    s64 exp_a = get_exp(a);
    s64 exp_b = get_exp(b);
    s64 exp_sum = exp_a + exp_b + exp_bias + carry;
    // printf("exp_a: %li, exp_b: %li, exp_bias: %i, carry: %b, exp_sum: %li\n", exp_a, exp_b, exp_bias, carry, exp_sum);

    // Denormalize (if normals become subnormal). Denormalizing moves the
    // decimal point left, and increases the exponent.
    signed norm_shift = exp_sum < MinExp ? min(MinExp - exp_sum, P) : 0;
    u64 sig_p = product >> (P - 1 + carry + norm_shift);
    s64 exp_p = exp_sum + norm_shift;
    // printf("product: %lx, carry: %d, exp_bias: %d, norm_shift: %d\n", product, carry, exp_bias, norm_shift);
    // printf("sig_p: %lx\n", sig_p);

    // Round
    u8 add_to_sig; // this is what we're deciding
    u8 round = get_bits(product, P - 2 + carry + norm_shift, P - 2 + carry + norm_shift);
    u8 sticky = !!get_bits(product, P - 3 + carry + norm_shift, 0);
    switch (RMode) {
    case PF_ROUND_TO_NEAREST_TIES_TO_EVEN:
      add_to_sig = (round & sticky) |
                   ((round & !sticky) ? get_bits(sig_p, 0, 0) : 0);
      break;
    case PF_ROUND_ZERO:
      add_to_sig = 0;
      break;
    case PF_ROUND_DOWN:
      add_to_sig = sign ? round | sticky : 0;
      break;
    case PF_ROUND_UP:
      add_to_sig = sign ? 0 : round | sticky;
      break;
    default:
      err(EXIT_FAILURE, "Unknown rounding mode");
    }
    u64 temp_sig_p = sig_p + add_to_sig;
    // printf("RMode: %s, sign: %b, r:%d s:%d, add_to_sig:%d, product: %lx\n", rounding_mode_names[RMode], sign, round,
    //        sticky, add_to_sig, product);
    // printf("temp_sig post rounding: %lx\n", temp_sig_p);

    // Normalization post rounding. If we carry post-rounding we may need to
    // move the decimal place left and increase the exponent.
    u8 rounding_carry = get_bits(temp_sig_p, P, P);
    u64 final_sig_p = temp_sig_p >> rounding_carry; // sig_p must be all 0s. won't re-round.
    s64 final_exp_p = exp_p + rounding_carry;
    // printf("final_sig_p post rounding normalization: %lx, final_exp: %li\n", final_sig_p, final_exp_p);
    // printf("Rounding carry: %d\n", rounding_carry);

    u8 is_zero = final_exp_p < MinExp;
    u8 is_sub = (final_exp_p == MinExp) & !get_bits(final_sig_p, P-1, P-1);

    // Check for special inputs, and decide on outputs
    u8 input_is_inf = pfloat_is_inf(a) || pfloat_is_inf(b);
    u8 input_is_nan = pfloat_is_nan(a) || pfloat_is_nan(b);
    u8 input_is_zero = pfloat_is_zero(a) || pfloat_is_zero(b);

    unsigned p_bits, q_bits;
    if (input_is_inf || input_is_nan || input_is_zero) {
      p_bits = input_is_nan;
      q_bits = (input_is_zero & !input_is_nan) ? 0 : (1UL << Q) - 1;
    } else {
      if (exp_sum > MaxExp) {
        // infinity logic
        u8 clamp_to_nmax;
        switch (RMode) {
        case PF_ROUND_TO_NEAREST_TIES_TO_EVEN:
          clamp_to_nmax = 0;
          break;
        case PF_ROUND_ZERO:
          clamp_to_nmax = 1;
          break;
        case PF_ROUND_DOWN:
          clamp_to_nmax = !sign;
          break;
        case PF_ROUND_UP:
          clamp_to_nmax = sign;
          break;
        default:
          break;
        }
        p_bits = clamp_to_nmax ? (1UL << (P - 1)) - 1 : 0;
        q_bits = ((1UL << Q) - 1 - clamp_to_nmax);
      } else {
        u8 avoid_zero = (sign & (RMode == PF_ROUND_DOWN)) | (!sign & (RMode == PF_ROUND_UP));
        p_bits = is_zero ? avoid_zero : get_bits(final_sig_p, P - 2, 0);
        q_bits = is_zero ? 0 : final_exp_p + Bias - is_sub;
      }
    }
    pfloat_t p = {.data = {sign << (P + Q - 1) | q_bits << (P - 1) | p_bits},
                  .p = P,
                  .q = Q,
                  .rmode = RMode};
    // printf("is_nan: %b, p_bits: %x, q_bits: %x, is_inf: "
    //        "%b, is_sub: %b\n",
    //        input_is_nan, p_bits, q_bits, input_is_inf, is_sub);
    return p;
  } else {
    err(EXIT_FAILURE, "PFloat does not support large arithmetic yet");
  }
}
