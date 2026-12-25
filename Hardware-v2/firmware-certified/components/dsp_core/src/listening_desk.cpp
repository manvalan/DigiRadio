// uses-cert: stamp-file GOLD 9925-73A6-9EA3-5A17
/// @file
/// What the listener hears on program v6: one input or the beep.

#include "dsp/listening_desk.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "dsp/strip_writer_constants.hpp"
#include "dsp/factory_scenes.hpp"

namespace dsp {

static_assert(static_cast<int>(TrimInput::Radio)
        == static_cast<int>(MixerInput::Radio)
    && static_cast<int>(TrimInput::Bluetooth)
        == static_cast<int>(MixerInput::Bluetooth)
    && static_cast<int>(TrimInput::Esp32)
        == static_cast<int>(MixerInput::Esp32),
    "a trim names the strip of its input");

namespace {

/// The input of a source that is not the beep.
// uses-cert: stamp GOLD D031-3B4E-46CF-B75B
MixerInput inputOf(SourceIndex source)
{
    if (source == SourceIndex::Bluetooth) {
        return MixerInput::Bluetooth;
    }
    return source == SourceIndex::Esp32 ? MixerInput::Esp32
                                        : MixerInput::Radio;
}

/// The strip gain of a level: every level of an input is inside its range.
// uses-cert: stamp GOLD 76BB-B891-4DC2-3876
mixer::ChannelGain gainOf(TrimGain level)
{
    const core::Level<core::ddB> tenths{static_cast<std::int32_t>(
        std::lround(level.decibels() * mixer::kTenthsPerDecibel))};
    return *mixer::ChannelGain::make(tenths);
}

/// Every input at 0 dB.
// uses-cert: stamp GOLD 7BFC-3479-841C-DEE5
InputLevels unityLevels()
{
    const TrimGain unity = *TrimGain::make(0);
    return {unity, unity, unity};
}

}  // namespace

// uses-cert: stamp GOLD DBF7-D664-063C-0860
ListeningDesk::ListeningDesk(DeskPorts ports) noexcept
    : ports_(ports),
      crossfade_(ports.inputs),
      beep_(ports.writer),
      scene_(mixer::factoryScene(mixer::FactoryScene::Radio)),
      levels_(unityLevels())
{
}

// uses-cert: stamp GOLD C9C4-9B88-CB50-DD91
std::expected<void, DspError> ListeningDesk::listen(SourceIndex source)
{
    return requireRunning(ports_.probe).and_then([this, source] {
        return source == SourceIndex::Beep ? beep_.start()
                                           : listenTo(inputOf(source));
    });
}

// uses-cert: stamp GOLD 2224-0B91-00EB-CEAF
std::expected<void, DspError> ListeningDesk::trim(const SetSourceTrim& wanted)
{
    const auto input = static_cast<MixerInput>(wanted.input);
    TrimGain& level = levels_.at(static_cast<std::size_t>(input));
    const TrimGain before = level;
    level = wanted.gain;
    if (input != listened_) {
        return {};
    }
    const auto done = cross(input);
    if (!done) {
        level = before;
    }
    return done;
}

// uses-cert: stamp GOLD FEC2-4EEA-ADBA-692B
std::expected<void, DspError> ListeningDesk::restore()
{
    crossfade_.reset();
    beep_.reset();
    scene_ = mixer::factoryScene(mixer::FactoryScene::Radio);
    listened_ = MixerInput::Radio;
    return cross(MixerInput::Radio);
}

/// The programme comes back up even if the cross failed: what it brought
/// back must be heard.
// uses-cert: stamp GOLD 5392-E422-85A8-B6DC
std::expected<void, DspError> ListeningDesk::listenTo(MixerInput input)
{
    return beep_.stop().and_then([this, input] {
        const auto crossed = cross(input);
        const auto released = beep_.release();
        return crossed ? released : crossed;
    });
}

/// A failed cross is settled inside the same command, unless an older one was
/// already pending: then both repairs would not fit in its time, and the next
/// command settles first.
// uses-cert: stamp GOLD 38B3-70AE-5AC0-4834
std::expected<void, DspError> ListeningDesk::cross(MixerInput input)
{
    const mixer::SourceChange change = changeTo(input);
    const bool older = crossfade_.pending();
    const auto done =
        crossfade_.fade(scene_, change, ports_.banks.soundingBoost());
    if (done) {
        adopt(change);
    } else if (!older) {
        static_cast<void>(crossfade_.settle());
    }
    return done;
}

/// From the input heard to that one, at the level it was given.
// uses-cert: stamp GOLD E6D4-CB37-E125-CC8C
mixer::SourceChange ListeningDesk::changeTo(MixerInput input) const
{
    return {listened_, input,
            gainOf(levels_.at(static_cast<std::size_t>(input)))};
}

// uses-cert: stamp GOLD 1DEF-792E-B199-EFC8
void ListeningDesk::adopt(const mixer::SourceChange& change)
{
    scene_ = mixer::SourceCrossfade::sceneAfter(scene_, change);
    listened_ = change.to;
}

}  // namespace dsp
