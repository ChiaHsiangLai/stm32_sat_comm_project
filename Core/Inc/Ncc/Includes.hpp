#pragma once

// Embedded (bare-metal + FreeRTOS) replacement for the mininet-v2 Includes.hpp.
// POSIX-only headers (sockets, unistd, filesystem, native threading) are removed;
// the ported model files only need containers, strings and arithmetic.

#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <memory>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <sstream>
#include <map>
#include <tuple>
#include <list>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <deque>
#include <random>
#include <functional>
#include <set>
#include <cstdlib>
#include <cstdio>
#include <iomanip>
#include <unordered_map>
#include <complex>
#include <queue>
#include <mutex>

// GetBasePath() backed log/figure-export paths in the original code by locating the
// running executable on disk (readlink("/proc/self/exe", ...)). There is no filesystem
// on the MCU, so this always resolves to a fixed placeholder; nothing in the embedded
// build actually reads or writes at this path.
inline std::string GetBasePath()
{
    return ".";
}
