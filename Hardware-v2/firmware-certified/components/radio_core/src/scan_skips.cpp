// uses-cert: stamp-file GOLD D119-761B-BE66-2BD3
/// @file
/// The count of the skipped channels.

#include "radio/scan_skips.hpp"

#include "radio/scan_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 924C-7CE8-0A84-F6A7
bool isOutOfReach(RadioError error) noexcept
{
    return error == RadioError::ChipMute || error == RadioError::Bus;
}

// uses-cert: stamp GOLD 063A-FF3C-965F-F1CE
void ScanSkips::noteRead() noexcept
{
    ++read_;
    inARow_ = 0;
}

// uses-cert: stamp GOLD 01A8-AF4E-FB60-1472
StepStatus ScanSkips::noteRefusal(const ScanFault& fault) noexcept
{
    last_ = fault;
    ++skipped_;
    ++inARow_;
    return inARow_ >= kScanFailuresInARow ? ScanStep::Failed
                                          : ScanStep::Continue;
}

// uses-cert: stamp GOLD C256-A7D2-FEA6-B8E5
StepStatus ScanSkips::verdict(StepStatus how) const noexcept
{
    const bool nothingRead = skipped_ > 0 && read_ == 0;
    return how == ScanStep::Done && nothingRead ? ScanStep::Failed : how;
}

// uses-cert: stamp GOLD D789-430F-C2B0-C973
std::size_t ScanSkips::skipped() const noexcept
{
    return skipped_;
}

// uses-cert: stamp GOLD 87B9-F2C6-188B-821C
std::optional<ScanFault> ScanSkips::lastFault() const noexcept
{
    return last_;
}

}  // namespace radio
