// uses-cert: stamp-file GOLD 31E4-0EFB-76DC-17ED
/// @file
/// Switches the optical output on and off, mute and transmitter in order.

#include "dsp/toslink_power.hpp"

#include "dsp/toslink_constants.hpp"

namespace dsp::mixer {

namespace {

using Done = std::expected<void, DspError>;

/// The error a refused command answers with.
// uses-cert: stamp GOLD 0A16-33B0-4B7C-7585
DspError errorOf(ToslinkRefusal refusal)
{
    switch (refusal) {
        case ToslinkRefusal::AnalogOff:
            return DspError::NotPowered;
        case ToslinkRefusal::CoreNotRunning:
            return DspError::CoreNotRunning;
        case ToslinkRefusal::Download:
        case ToslinkRefusal::OtaUpdate:
            break;
    }
    return DspError::Busy;
}

/// The state a confirmed power gives.
// uses-cert: stamp GOLD 0924-E6F2-E2EF-9251
OpticalState stateOf(OutputPower power)
{
    return power == OutputPower::On ? OpticalState::On : OpticalState::Off;
}

}  // namespace

// uses-cert: stamp GOLD BA4A-DC16-3608-E434
std::expected<void, DspError> ToslinkPower::set(
    MixerOutput output, OutputPower power)
{
    if (output != MixerOutput::Toslink) {
        return std::unexpected(DspError::BadArgument);
    }
    if (const auto refusal = ports_.conditions.refusal()) {
        return std::unexpected(errorOf(*refusal));
    }
    return power == OutputPower::On ? switchOn() : switchOff();
}

// uses-cert: stamp GOLD 4CD8-1912-E077-109E
std::expected<void, DspError> ToslinkPower::afterDownload()
{
    const Done muted = closeMute();
    const Done off = put(OutputPower::Off);
    return off ? muted : off;
}

// uses-cert: stamp GOLD 907F-A92B-036D-A22B
std::expected<void, DspError> ToslinkPower::switchOn()
{
    const auto read = ports_.enable.read();
    doubtUnlessRead(read);
    return read.and_then([this](OutputPower held) -> Done {
        if (held == OutputPower::On) {
            state_ = OpticalState::On;
            return {};
        }
        return closeMute().and_then([this] { return put(OutputPower::On); });
    });
}

// uses-cert: stamp GOLD 1F47-C6E5-9295-A3A9
std::expected<void, DspError> ToslinkPower::switchOff()
{
    return closeMute()
        .and_then([this] {
            const auto read = ports_.enable.read();
            doubtUnlessRead(read);
            return read;
        })
        .and_then([this](OutputPower held) -> Done {
            if (held == OutputPower::Off) {
                state_ = OpticalState::Off;
                return {};
            }
            return put(OutputPower::Off);
        });
}

// uses-cert: stamp GOLD E95D-AE61-433B-9FCD
std::expected<void, DspError> ToslinkPower::closeMute()
{
    return ports_.outputs.mute(MixerOutput::Toslink, MuteState::Muted);
}

// uses-cert: stamp GOLD 5730-966E-00E4-97A0
void ToslinkPower::doubtUnlessRead(
    const std::expected<OutputPower, DspError>& read)
{
    if (!read) {
        state_ = OpticalState::Unknown;
    }
}

// uses-cert: stamp GOLD 5B2A-274C-CC8E-EEBA
std::expected<void, DspError> ToslinkPower::put(OutputPower wanted)
{
    for (std::uint32_t attempt = 0; attempt < kSpdifTxAttempts; ++attempt) {
        state_ = OpticalState::Unknown;
        const auto held = ports_.enable.write(wanted).and_then(
            [this] { return ports_.enable.read(); });
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held == wanted) {
            state_ = stateOf(wanted);
            return {};
        }
    }
    return std::unexpected(DspError::ReadbackMismatch);
}

}  // namespace dsp::mixer
