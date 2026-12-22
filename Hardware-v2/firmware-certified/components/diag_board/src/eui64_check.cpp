// uses-cert: stamp-file GOLD F32D-126B-7B84-6CF9
/// @file
/// Verdict of the factory identifier.

#include "diag_board/eui64_check.hpp"

#include "diag_board/diag_board_constants.hpp"
#include "diag_board/reading_stamp.hpp"

namespace diag {

namespace {

/// The words of a failed read. The driver answers Driver for a short read.
// uses-cert: stamp GOLD 1451-5857-DD57-2109
const char* detailOf(platform::PlatformError error) noexcept
{
    switch (error) {
    case platform::PlatformError::Nack:
        return kNackDetail;
    case platform::PlatformError::Driver:
        return kShortReadDetail;
    default:
        return kBusErrorDetail;
    }
}

}  // namespace

// uses-cert: stamp GOLD C81E-F638-4BCA-2792
void Eui64Check::onRead(
    const platform::PlatformResult<storage::Eui64>& eui,
    core::Instant<core::ms> at)
{
    const Outcome outcome = eui ? Outcome::Passed : Outcome::Failed;
    cell_.publish(makeReading(
        outcome, eui ? kOkDetail : detailOf(eui.error()), stampOf(at)));
}

// uses-cert: stamp GOLD A2CD-D208-C16E-C415
Reading Eui64Check::read() const
{
    return cell_.read();
}

}  // namespace diag
