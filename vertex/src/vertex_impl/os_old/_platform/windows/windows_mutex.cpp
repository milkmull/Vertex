#pragma once

//#include "vertex/os/mutex.hpp"
//#include "vertex_impl/os/_platform/windows/windows_header.hpp"
//
//namespace vx {
//namespace os {
//
//#define get_lock(mtx) mtx.get<SRWLOCK>()
//
//success mutex_create(mutex_storage& mtx)
//{
//    auto& lock = get_lock(mtx);
//    lock = SRWLOCK_INIT;
//    ::InitializeSRWLock(&lock);
//    return success{};
//}
//
//void mutex_destroy(mutex_storage& mtx)
//{
//    // No cleanup required for SRW Locks.
//}
//
//success mutex_lock(mutex_storage& mtx)
//{
//    // Acquire the lock exclusively
//    auto& lock = get_lock(mtx);
//    ::AcquireSRWLockExclusive(&lock);
//    return success{};
//}
//
//bool mutex_try_lock(mutex_storage& mtx)
//{
//    auto& lock = get_lock(mtx);
//    const auto result = ::TryAcquireSRWLockExclusive(&lock);
//    return (result != 0);
//}
//
//void mutex_unlock(mutex_storage& mtx)
//{
//    // Leave critical section
//    auto& lock = get_lock(mtx);
//    _Analysis_assume_lock_held_(*lock);
//    ::ReleaseSRWLockExclusive(&lock);
//}
//
//} // namespace os
//} // namespace vx
