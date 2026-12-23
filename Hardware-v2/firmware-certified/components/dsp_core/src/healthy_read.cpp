// uses-cert: stamp-file GOLD ED35-D900-518B-9305
/// @file
/// Rules that decide whether a register read proves anything.

#include "dsp/healthy_read.hpp"

#include <utility>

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

// uses-cert: stamp GOLD B60E-DB75-74C0-292E
bool isRunningState(CoreStatusWord word)
{
    const std::uint16_t state = std::to_underlying(word) & kCoreStateMask;
    return state == kCoreStateRunning || state == kCoreStateSleeping
        || state == kCoreStateStalled;
}

// uses-cert: stamp GOLD 7DA5-1712-9F5A-C9F5
std::expected<void, DspError> verifyPllLocked(const RegisterRead& raw)
{
    if (raw && *raw == kSilentLowValue) {
        return std::unexpected(DspError::PllNoLock);
    }
    return expectValue(raw, kPllLockedFlag, DspError::Unhealthy);
}

// uses-cert: stamp GOLD 7F30-F894-F0BA-1C18
std::expected<void, DspError> verifyCoreRunning(const RegisterRead& raw)
{
    const RegisterRead read = healthyRead(raw);
    if (!read) {
        return std::unexpected(read.error());
    }
    if (!isRunningState(CoreStatusWord{*read})) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

}  // namespace dsp
