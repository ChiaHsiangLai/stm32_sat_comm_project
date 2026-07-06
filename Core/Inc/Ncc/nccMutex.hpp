#pragma once

// Drop-in replacement for std::mutex: the ARM GNU toolchain's libstdc++ here is built
// single-threaded (no gthreads), so <mutex>/<thread> declare no usable types. This
// wraps a CMSIS-RTOS v2 mutex behind the lock()/unlock()/try_lock() surface that
// std::lock_guard expects, so ported call sites (std::lock_guard<NccMutex>) are
// unchanged from the original std::lock_guard<std::mutex> usage.
//
// Define NCC_HOST_BUILD when compile-checking these files off-target (no FreeRTOS
// available); it falls back to a no-op single-threaded stub.

#if defined(NCC_HOST_BUILD)

class NccMutex
{
    public:

        void lock() {}
        void unlock() {}
        bool try_lock() { return true; }
};

#else

#include "cmsis_os2.h"

class NccMutex
{
    public:

        NccMutex()
        {
            m_id = osMutexNew(nullptr);
        }

        ~NccMutex()
        {
            if (m_id) osMutexDelete(m_id);
        }

        NccMutex(const NccMutex&) = delete;
        NccMutex& operator=(const NccMutex&) = delete;

        void lock()
        {
            osMutexAcquire(m_id, osWaitForever);
        }

        void unlock()
        {
            osMutexRelease(m_id);
        }

        bool try_lock()
        {
            return osMutexAcquire(m_id, 0) == osOK;
        }

    private:

        osMutexId_t m_id;
};

#endif
