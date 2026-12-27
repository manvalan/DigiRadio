// uses-cert: stamp-file GOLD 249C-3558-F796-B925
/// @file
/// The count of the skipped channels.

#include "radio/scan_skips.hpp"

#include "radio/scan_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD FDBE-5790-4138-A0C5
void ScanSkips::noteRead() noexcept
{
    ++read_;
    inARow_ = 0;
}

// uses-cert: stamp GOLD 67E7-A551-D2EC-6E25
StepStatus ScanSkips::noteRefusal() noexcept
{
    ++skipped_;
    ++inARow_;
    return inARow_ >= kScanFailuresInARow ? ScanStep::Failed
                                          : ScanStep::Continue;
}

// uses-cert: stamp GOLD 17D1-D7B2-478F-0A9D
StepStatus ScanSkips::verdict(StepStatus how) const noexcept
{
    const bool nothingRead = skipped_ > 0 && read_ == 0;
    return how == ScanStep::Done && nothingRead ? ScanStep::Failed : how;
}

// uses-cert: stamp GOLD FAD8-E0F5-14CA-413F
std::size_t ScanSkips::skipped() const noexcept
{
    return skipped_;
}

}  // namespace radio
