#pragma once

#define VX_PRIV_ATOMIC_LOCK_FREE_1 0
#define VX_PRIV_ATOMIC_LOCK_FREE_2 0
#define VX_PRIV_ATOMIC_LOCK_FREE_4 0
#define VX_PRIV_ATOMIC_LOCK_FREE_8 0

// The generic thread fence goes through the lock pool, not a real CPU fence.
#define VX_PRIV_ATOMIC_HAS_NATIVE_THREAD_FENCE 0
