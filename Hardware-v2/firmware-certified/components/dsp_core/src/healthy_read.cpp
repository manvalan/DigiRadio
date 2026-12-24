// uses-cert: stamp-file GOLD 93ED-6BF3-6373-3C15
/// @file
/// Rules that decide whether a register read proves anything.

#include "dsp/healthy_read.hpp"

#include <utility>

#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

/// Passes when a healthy read equals the wanted value, else tells why not.
// uses-cert: stamp GOLD 0280-C564-3371-3AA6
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

// uses-cert: stamp GOLD 0B6B-0B06-864B-C0D2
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

// uses-cert: stamp GOLD 6087-2DD3-55A1-B1F1
bool isRunningState(CoreStatusWord word)
{
    const std::uint16_t state = std::to_underlying(word) & kCoreStateMask;
    return state == kCoreStateRunning || state == kCoreStateSleeping
        || state == kCoreStateStalled;
}

// uses-cert: stamp GOLD 9220-D149-C3FF-907F
std::expected<void, DspError> verifyPllLocked(const RegisterRead& raw)
{
    if (raw && *raw == kSilentLowValue) {
        return std::unexpected(DspError::PllNoLock);
    }
    return expectValue(raw, kPllLockedFlag, DspError::Unhealthy);
}

// uses-cert: stamp GOLD 1A57-E263-41E5-D53D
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
