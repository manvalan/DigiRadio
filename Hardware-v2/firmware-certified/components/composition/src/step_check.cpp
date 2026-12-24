// uses-cert: stamp-file GOLD BE9C-2FB0-79BF-65A9
/// @file
/// The diag check of one start step: the step records, diag reads.

#include "composition/step_check.hpp"

#include <cstddef>
#include <cstdint>

#include "composition/composition_constants.hpp"
#include "diag/reading_stamp.hpp"

namespace composition {

// uses-cert: stamp GOLD 20F8-120B-85CD-8DD4
diag::Reading readingOf(const platform::PlatformStatus& status,
                        core::Instant<core::ms> at)
{
    const std::uint32_t stamp = diag::stampOf(at);
    if (status) {
        return diag::makeReading(diag::Outcome::Passed, kPassedDetail, stamp);
    }
    const auto index = static_cast<std::size_t>(status.error());
    return diag::makeReading(diag::Outcome::Failed, kErrorDetails.at(index),
                             stamp);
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
