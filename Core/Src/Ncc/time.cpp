#include "Includes.hpp"

#include "time.hpp"

// Embedded replacement for the mininet-v2 Time class: the original used
// std::chrono::system_clock (wall-clock) and std::this_thread::sleep_for, neither
// of which exist bare-metal. Now()/Sleep() are rebased on the FreeRTOS tick count,
// so all durations here are "seconds since scheduler start" rather than wall-clock
// time — the scheduling logic (superframe periods, CR/DAMA persistence counters)
// only ever computes *differences* between Time::Now() samples, so this is a
// transparent substitution. Print() drops the calendar formatting (no RTC/wall
// clock on the MCU) and just prints elapsed seconds.

#if defined(NCC_HOST_BUILD)
#include <chrono>
#include <thread>
static double HostNowSeconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
#else
#include "cmsis_os2.h"
#endif

namespace tron
{

double
Time::Now()
{
#if defined(NCC_HOST_BUILD)
    return HostNowSeconds();
#else
    return static_cast<double>(osKernelGetTickCount()) / static_cast<double>(osKernelGetTickFreq());
#endif
}

void
Time::Sleep(double time)
{
    if (time <= 0.0) return;
#if defined(NCC_HOST_BUILD)
    std::this_thread::sleep_for(std::chrono::duration<double>(time));
#else
    osDelay(static_cast<uint32_t>(time * 1000.0));
#endif
}

std::string
Time::Print(double epoch_seconds)
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3) << epoch_seconds << "s";
    return oss.str();
}

}
