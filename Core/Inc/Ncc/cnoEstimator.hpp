#pragma once
#include "Includes.hpp"

namespace tron
{

class CnoEstimator
{
    public:

        typedef enum
        {
            LAST,    // Last value in the given window returned
            MINIMUM, // Minimum value in the given window returned
            AVERAGE  // Average value in the given window returned
        } EstimationMode;

        // Constructs the estimator with the chosen aggregation mode and sliding-window duration (seconds).
        CnoEstimator(EstimationMode mode, double window);

        // Public entry point: removes stale samples then delegates to DoGetCnoEstimation.
        double GetCnoEstimation();

        // Computes and returns the C/N0 estimate from the current sample window.
        double DoGetCnoEstimation();

        // Accumulates a (timestamp, value) pair into a running sum, skipping NaN values.
        static inline double AddToSum(double currentSum, const std::pair<double, double>& sample)
        {
            double newSum = currentSum;

            if (!std::isnan(sample.second))
            {
                newSum += sample.second;
            }

            return newSum;
        }

        // Public entry point: timestamps and stores a new C/N0 measurement.
        void AddSample(double sample);

        // Inserts the sample keyed by current time into the internal sample map.
        void DoAddSample(double sample);

        // Erases samples whose timestamps fall outside the current sliding window.
        void ClearOutdatedSamples();

    private:

        // Alias for the time-indexed sample container (key = timestamp in seconds, value = C/N0 in dBHz).
        typedef std::map<double, double> SampleMap_t;

        // Stores all C/N0 samples within the active window, ordered by time.
        SampleMap_t m_samples;

        // Determines whether the estimator returns the last, minimum, or average sample.
        EstimationMode m_mode;

        // Length of the sliding observation window in seconds; samples older than this are discarded.
        double m_window;
};

}
