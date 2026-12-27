// uses-cert: stamp-file GOLD C81D-AF49-5166-8D1B
/// @file
/// The facts of the decision of the sleep.
#include "composition/sleep_facts_source.hpp"

namespace composition {

// uses-cert: stamp GOLD 72BC-FCB7-BD4F-C695
SleepFactsSource::SleepFactsSource(const SleepFactsPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 8571-6C3E-E161-9A98
power::SleepFacts SleepFactsSource::read(
    core::Instant<core::ms> /*now*/) const
{
    return {};
}

}  // namespace composition
