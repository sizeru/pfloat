<!--
SPDX-FileCopyrightText: 2026 Nathan Williams <nathanwilliams@utexas.edu>

SPDX-License-Identifier: GFDL-1.3
-->

# A Parameterized Floating Point Library
This library implementes parameterized floating-point operations.
It is intended as a reference implementation for hardware floating point units.
Of course, it can also be used to check software implementations.

# Usage
```cpp
#include "pfloat.h"
#include <assert.h>
int main() {
  // Setup of floating point system
  pfloat_t x = {0}, y = {0}, z = {0};
  pfloat_set_exp(&x, 8);
  pfloat_set_precision(&x, 8);
  pfloat_set_exp(&y, 8);
  pfloat_set_precision(&y, 8);
  pfloat_set_exp(&z, 8);
  pfloat_set_precision(&z, 8);
  pfloat_set_rounding_mode(&x, PF_ROUND_TO_NEAREST_TIES_TO_EVEN);
  pfloat_set_rounding_mode(&y, PF_ROUND_TO_NEAREST_TIES_TO_EVEN);

  x.data.bits = 0x4020; // 2.5
  y.data.bits = 0x4060; // 3.5
  z.data.bits = 0x410c; // 8.75
  pfloat_t prod = pfloat_multiply(x, y);
  assert(pfloat_eq(prod, z));
  assert(!pfloat_eq(prod, x));
  return 0;
}
```

# Background
This library was created as part of an autograder that verifies a floating point multiplier for UT Austin's Advanced Computer Architecture class (C S 350C).

# Known Discrepancies
Our library, when approaching zero from the negative side, on the rounding mode `ROUND_DOWN`, will output `-N_min`, while the standard library for bfloat16 outputs 0.
I believe the behavior of this library conforms with IEEE-753 spec.

# License
This software is licensed under MPL-2.0,
and its documentation under GFDL-1.3.
[Reuse Software's compliance tool](https://reuse.software) can be used to check license compliance during development.

