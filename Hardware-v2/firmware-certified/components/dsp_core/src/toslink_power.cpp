// uses-cert: stamp-file GOLD F1EB-61E9-10DB-7106
/// @file
/// Switches the optical output on and off, mute and transmitter in order.

#include "dsp/toslink_power.hpp"

#include <cstdint>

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

/// Writes the register and reads it back, once more if it disagrees.
template <typename Register>
// uses-cert: stamp GOLD 37CB-DBF6-C7B3-56C3
Done confirmed(Register& reg, OutputPower wanted)
{
    for (std::uint32_t attempt = 0; attempt < kSpdifTxAttempts; ++attempt) {
        const auto held = reg.write(wanted).and_then(
            [&reg] { return reg.read(); });
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held == wanted) {
            return {};
        }
    }
    return std::unexpected(DspError::ReadbackMismatch);
}

/// The pin powered, then the transmitter enabled: never enabled on a pin
/// that did not confirm.
// uses-cert: stamp GOLD C414-C3AC-BE87-CFB8
Done powerUp(const ToslinkPorts& ports)
{
    return confirmed(ports.pin, OutputPower::On).and_then(
        [&ports] { return confirmed(ports.enable, OutputPower::On); });
}

/// The transmitter disabled, then its pin let fall: the pin is written
/// even when the enable fails, so that the LED goes dark if it can.
// uses-cert: stamp GOLD 8A93-7517-1333-CAFC
Done powerDown(const ToslinkPorts& ports)
{
    const Done disabled = confirmed(ports.enable, OutputPower::Off);
    const Done unpowered = confirmed(ports.pin, OutputPower::Off);
    return disabled ? unpowered : disabled;
}

/// Whether both registers read as wanted.
// uses-cert: stamp GOLD 24A8-F316-B9B2-5E43
std::expected<bool, DspError> bothRead(const ToslinkPorts& ports,
                                       OutputPower wanted)
{
    return ports.pin.read().and_then([&ports, wanted](OutputPower pin) {
        return ports.enable.read().transform(
            [pin, wanted](OutputPower enable) {
                return pin == wanted && enable == wanted;
            });
    });
}

}  // namespace

// uses-cert: stamp GOLD 18CD-E854-BD95-0023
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

// uses-cert: stamp GOLD DB90-B77A-216B-7261
std::expected<void, DspError> ToslinkPower::afterDownload()
{
    const Done muted = closeMute();
    const Done off = put(OutputPower::Off);
    return off ? muted : off;
}

// uses-cert: stamp GOLD 0966-45F5-D6E2-65DE
std::expected<void, DspError> ToslinkPower::switchOn()
{
    const auto read = bothRead(ports_, OutputPower::On);
    doubtUnlessRead(read);
    return read.and_then([this](bool on) -> Done {
        if (on) {
            state_ = OpticalState::On;
            return {};
        }
        return closeMute().and_then([this] { return put(OutputPower::On); });
    });
}

// uses-cert: stamp GOLD 57D9-433D-7819-FAB0
std::expected<void, DspError> ToslinkPower::switchOff()
{
    return closeMute()
        .and_then([this] {
            const auto read = bothRead(ports_, OutputPower::Off);
            doubtUnlessRead(read);
            return read;
        })
        .and_then([this](bool off) -> Done {
            if (off) {
                state_ = OpticalState::Off;
                return {};
            }
            return put(OutputPower::Off);
        });
}

// uses-cert: stamp GOLD 3743-4A31-9AB9-5EED
std::expected<void, DspError> ToslinkPower::closeMute()
{
    return ports_.outputs.mute(MixerOutput::Toslink, MuteState::Muted);
}

// uses-cert: stamp GOLD 0160-4FC7-84FB-E005
void ToslinkPower::doubtUnlessRead(const std::expected<bool, DspError>& read)
{
    if (!read) {
        state_ = OpticalState::Unknown;
    }
}

// uses-cert: stamp GOLD C72A-AABD-4829-06EA
std::expected<void, DspError> ToslinkPower::put(OutputPower wanted)
{
    state_ = OpticalState::Unknown;
    const Done done =
        wanted == OutputPower::On ? powerUp(ports_) : powerDown(ports_);
    if (done) {
        state_ = stateOf(wanted);
    }
    return done;
}

}  // namespace dsp::mixer
