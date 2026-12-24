// uses-cert: stamp-file GOLD FBD0-9F04-899A-0F40
/// @file
/// The diag check of one start step: the step records, diag reads.

#include "composition/step_check.hpp"

#include <cstddef>
#include <cstdint>

#include "composition/composition_constants.hpp"
#include "diag/reading_stamp.hpp"

namespace composition {

// uses-cert: stamp GOLD AA0C-33E6-23C9-9820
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

// uses-cert: stamp GOLD D4AC-4AEC-981A-B6F9
void StepCheck::record(const diag::Reading& reading)
{
    const std::scoped_lock guard{lock_};
    reading_ = reading;
}

// uses-cert: stamp GOLD 9374-25F8-10EB-F3CB
diag::Reading StepCheck::read() const
{
    const std::scoped_lock guard{lock_};
    return reading_;
}

}  // namespace composition
