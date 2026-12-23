// uses-cert: stamp-file GOLD 7B7D-877F-0E8A-E01A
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

/// True for the states in which the core is running: see kCoreStateMask.
// uses-cert: stamp GOLD 9850-E9A2-6CBF-84E1
bool isRunningState(std::uint16_t word)
{
    const std::uint16_t state = word & kCoreStateMask;
    return state == kCoreStateRunning || state == kCoreStateSleeping
        || state == kCoreStateStalled;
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

// uses-cert: stamp GOLD 7DA5-1712-9F5A-C9F5
std::expected<void, DspError> verifyPllLocked(const RegisterRead& raw)
{
    if (raw && *raw == kSilentLowValue) {
        return std::unexpected(DspError::PllNoLock);
    }
    return expectValue(raw, kPllLockedFlag, DspError::Unhealthy);
}

// uses-cert: stamp GOLD DC74-512E-EBF6-221D
std::expected<void, DspError> verifyCoreRunning(const RegisterRead& raw)
{
    const RegisterRead read = healthyRead(raw);
    if (!read) {
        return std::unexpected(read.error());
    }
    if (!isRunningState(*read)) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

}  // namespace dsp
