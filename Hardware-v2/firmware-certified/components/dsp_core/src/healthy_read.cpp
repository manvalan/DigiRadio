// uses-cert: stamp-file GOLD 29A3-E79C-754A-B95E
/// @file
/// Rules that decide whether a register read proves anything.

#include "dsp/healthy_read.hpp"

#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

/// Passes when a healthy read equals the wanted value, else tells why not.
// uses-cert: stamp GOLD A1B4-AE65-BF94-A3F8
std::expected<void, DspError> expectValue(
    const RegisterRead& raw, std::uint16_t wanted, DspError otherwise)
{
    const RegisterRead read = healthyRead(raw);
    if (!read) {
        return std::unexpected(read.error());
    }
    if (*read != wanted) {
        return std::unexpected(otherwise);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD D0CC-A7B9-2147-3F25
RegisterRead healthyRead(const RegisterRead& raw)
{
    if (!raw) {
        return raw;
    }
    if (*raw == kSilentLowValue || *raw == kSilentHighValue) {
        return std::unexpected(DspError::Unhealthy);
    }
    return raw;
}

// uses-cert: stamp GOLD AA67-5B57-76A5-4E9B
std::expected<void, DspError> verifyPllLocked(const RegisterRead& raw)
{
    return expectValue(raw, kPllLockedValue, DspError::PllNoLock);
}

// uses-cert: stamp GOLD FB46-EC4F-CAD0-59A3
std::expected<void, DspError> verifyCoreRunning(const RegisterRead& raw)
{
    return expectValue(raw, kCoreRunningValue, DspError::CoreNotRunning);
}

}  // namespace dsp
