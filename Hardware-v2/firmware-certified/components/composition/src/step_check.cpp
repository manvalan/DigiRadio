// uses-cert: stamp-file GOLD DB0E-B535-A2FF-059D
/// @file
/// The diag check of one start step: the step records, diag reads.

#include "composition/step_check.hpp"

#include <cstddef>

#include "composition/composition_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 2153-8AFB-0262-38B3
diag::Reading readingOf(const platform::PlatformStatus& status)
{
    if (status) {
        return diag::makeReading(diag::Outcome::Passed, kPassedDetail);
    }
    const auto index = static_cast<std::size_t>(status.error());
    return diag::makeReading(diag::Outcome::Failed, kErrorDetails.at(index));
}

// uses-cert: stamp GOLD 4DF3-6B51-C85B-3BD8
void StepCheck::record(const diag::Reading& reading)
{
    const std::scoped_lock guard{lock_};
    reading_ = reading;
}

// uses-cert: stamp GOLD 1FA8-F0CF-4892-FEDA
diag::Reading StepCheck::read() const
{
    const std::scoped_lock guard{lock_};
    return reading_;
}

}  // namespace composition
