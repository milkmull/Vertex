#pragma once

// __builtin_trap: exists on every GNU-compatible compiler (GCC and Clang), so
// there is no version gate. It needs no header and no #pragma intrinsic, and
// unlike the C library calls it keeps working under -fno-builtin and in
// freestanding builds. It emits an illegal instruction (SIGILL on most
// targets), so the trap code has nowhere to go and is ignored.
#if defined(__GNUC__) || defined(__clang__)
    #define VX_DETAIL_TERM_GCC_HAVE_TRAP 1
#endif
