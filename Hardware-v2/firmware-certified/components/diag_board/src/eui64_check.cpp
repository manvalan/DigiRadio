// uses-cert: stamp-file GOLD F925-85F1-973D-2E8D
/// @file
/// Verdict of the factory identifier.

#include "diag_board/eui64_check.hpp"

#include "diag_board/diag_board_constants.hpp"
#include "diag/reading_stamp.hpp"

namespace diag {

namespace {

/// The words of a failed read. The driver answers Driver for a short read
/// and BadArgument for bytes that are all FF or all 00.
// uses-cert: stamp GOLD 1107-7553-E8BF-76C9
const char* detailOf(platform::PlatformError error) noexcept
{
    switch (error) {
    case platform::PlatformError::BadArgument:
        return kBlankEuiDetail;
    case platform::PlatformError::Nack:
        return kNackDetail;
    case platform::PlatformError::Driver:
        return kShortReadDetail;
    default:
        return kBusErrorDetail;
    }
}

}  // namespace

// uses-cert: stamp GOLD 837F-789A-EE59-B2F0
void Eui64Check::onRead(
    const platform::PlatformResult<storage::Eui64>& eui,
    core::Instant<core::ms> at)
{
    const Outcome outcome = eui ? Outcome::Passed : Outcome::Failed;
    cell_.publish(makeReading(
        outcome, eui ? kOkDetail : detailOf(eui.error()), stampOf(at)));
}

// uses-cert: stamp GOLD 5C9C-4500-9A3D-1C2D
Reading Eui64Check::read() const
{
    return cell_.read();
}

}  // namespace diag
