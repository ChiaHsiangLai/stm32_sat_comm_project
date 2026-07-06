#pragma once
#include "Includes.hpp"

namespace tron
{

class Time
{
    public:

        Time(){};

        // Returns the current wall-clock time in seconds since simulation start.
        static double Now();

        // Formats a delay value (in seconds) into a human-readable string for logging.
        static std::string Print(double t_delay);

        // Blocks the calling thread for the specified number of seconds.
        static void Sleep(double time);

    private:

};

}
