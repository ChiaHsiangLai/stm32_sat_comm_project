#include "Includes.hpp"

#include "cnoEstimator.hpp"
#include "time.hpp"

namespace tron
{

CnoEstimator::CnoEstimator(EstimationMode mode, double window):
m_mode(mode),
m_window(window)
{
}

double
CnoEstimator::GetCnoEstimation()
{
    return DoGetCnoEstimation();
}

double
CnoEstimator::DoGetCnoEstimation()
{
    double estimatedCno = NAN;

    ClearOutdatedSamples();

    if (m_samples.empty() == false)
    {
        switch (m_mode)
        {
            case LAST:

                estimatedCno = m_samples.begin()->second;

                break;

            case MINIMUM:
                
                for (SampleMap_t::const_iterator it = m_samples.begin(); it != m_samples.end(); it++)
                {
                    if (std::isnan(estimatedCno) || ((!std::isnan(it->second)) && (it->second < estimatedCno)))
                    {
                        estimatedCno = it->second;
                    }
                }
                break;

            case AVERAGE:

                estimatedCno = std::accumulate(m_samples.begin(),m_samples.end(),0.0,CnoEstimator::AddToSum) / m_samples.size();

                break;

            default:

                std::cout << "Not supported estimation mode!!!\n";

                break;
        }
    }

    return estimatedCno;
}

void
CnoEstimator::AddSample(double sample)
{
    DoAddSample(sample);
}

void
CnoEstimator::DoAddSample(double sample)
{
    switch (m_mode)
    {
        case EstimationMode::LAST:
        {
            m_samples.clear();
            m_samples.insert(std::make_pair(Time::Now(),sample));

            break;
        }
        case EstimationMode::MINIMUM:
        {
            ClearOutdatedSamples();
            m_samples.insert(std::make_pair(Time::Now(),sample));

            break;
        }
        case EstimationMode::AVERAGE:
        {
            ClearOutdatedSamples();
            m_samples.insert(std::make_pair(Time::Now(),sample));

            break;
        }
        default:

            std::cout << "Not supported estimation mode!!!\n";

            break;
    }
}

void
CnoEstimator::ClearOutdatedSamples()
{
    SampleMap_t::iterator itLastValid = m_samples.lower_bound(Time::Now() - m_window);

    m_samples.erase(m_samples.begin(), itLastValid);
}


}
