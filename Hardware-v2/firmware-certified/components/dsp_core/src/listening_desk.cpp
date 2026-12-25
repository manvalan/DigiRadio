// uses-cert: stamp-file GOLD 5C72-FA52-BCDB-22FA
/// @file
/// What the listener hears on program v6: one input or the beep.

#include "dsp/listening_desk.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "core/profile_ranges.hpp"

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
// uses-cert: stamp GOLD 6223-B9E2-59D5-EC39
std::array<mixer::ChannelGain, kMixerStripCount> unityLevels()
{
    return {mixer::kUnityChannel, mixer::kUnityChannel,
            mixer::kUnityChannel};
}

/// The trim of a gain, held in the range of a trim.
// uses-cert: stamp GOLD BE77-1EF6-A357-96EE
TrimGain trimOf(mixer::ChannelGain level)
{
    const auto tenths = std::clamp(level.value().value(),
        core::TrimGainRange::kMin.value(),
        core::TrimGainRange::kMax.value());
    return *TrimGain::make(tenths / mixer::kTenthsPerDecibel);
}

}  // namespace

// uses-cert: stamp GOLD 8A49-BFB9-4A64-457C
ListeningDesk::ListeningDesk(DeskPorts ports) noexcept
    : ports_(ports),
      crossfade_(ports.inputs),
      beep_(ports.writer),
      scene_(mixer::factoryScene(mixer::FactoryScene::Radio)),
      levels_(unityLevels())
{
}

// uses-cert: stamp GOLD CE35-21A3-02A3-EB43
std::expected<void, DspError> ListeningDesk::listen(SourceIndex source)
{
    return requireRunning(ports_.probe).and_then([this, source] {
        return source == SourceIndex::Beep ? beep_.start()
                                           : listenTo(inputOf(source));
    });
}

// uses-cert: stamp GOLD B2ED-51B8-4945-9B04
std::expected<void, DspError> ListeningDesk::trim(const SetSourceTrim& wanted)
{
    const auto input = static_cast<MixerInput>(wanted.input);
    mixer::ChannelGain& level =
        levels_.at(static_cast<std::size_t>(input));
    const mixer::ChannelGain before = level;
    level = gainOf(wanted.gain);
    if (input != listened_) {
        return {};
    }
    const auto done = cross(input);
    if (!done) {
        level = before;
    }
    return done;
}

// uses-cert: stamp GOLD 209E-1D2A-B65F-3CFD
std::expected<void, DspError> ListeningDesk::restore()
{
    crossfade_.reset();
    beep_.reset();
    scene_ = mixer::factoryScene(mixer::FactoryScene::Radio);
    listened_ = MixerInput::Radio;
    if (levels_.front() == mixer::kUnityChannel) {
        return {};
    }
    return cross(MixerInput::Radio);
}

/// The programme comes back up even if the cross failed: what it brought
/// back must be heard.
// uses-cert: stamp GOLD FD27-22CB-F3C9-1680
std::expected<void, DspError> ListeningDesk::listenTo(MixerInput input)
{
    return beep_.stop().and_then([this, input] {
        const auto crossed = cross(input);
        const auto released = beep_.release();
        return crossed ? released : crossed;
    });
}

/// A failed cross is settled inside the same command. An older one still
/// pending is settled first by the cross itself, and a failure there is
/// tried again here.
// uses-cert: stamp GOLD 32AB-68A2-09EF-C17B
std::expected<void, DspError> ListeningDesk::cross(MixerInput input)
{
    const mixer::SourceChange change = changeTo(input);
    const auto done =
        crossfade_.fade(scene_, change, ports_.banks.soundingBoost());
    if (done) {
        scene_ = mixer::SourceCrossfade::sceneAfter(scene_, change);
        listened_ = change.to;
    } else {
        static_cast<void>(crossfade_.settle());
    }
    return done;
}

/// From the input heard to that one, at the level it was given.
// uses-cert: stamp GOLD DC28-8FC3-B29F-70BF
mixer::SourceChange ListeningDesk::changeTo(MixerInput input) const
{
    return {listened_, input,
            levels_.at(static_cast<std::size_t>(input))};
}

// uses-cert: stamp GOLD 58D2-FBB1-4130-BBF5
InputLevels ListeningDesk::levels() const
{
    return {trimOf(levels_[0]), trimOf(levels_[1]), trimOf(levels_[2])};
}

// uses-cert: stamp GOLD 585E-5482-E758-F292
void ListeningDesk::adopt(const mixer::MixScene& playing)
{
    scene_ = playing;
    for (std::size_t at = 0; at < levels_.size(); ++at) {
        const auto gain =
            playing.input(static_cast<MixerInput>(at)).level;
        if (!mixer::isClosed(gain)) {
            levels_.at(at) = gain;
        }
    }
}

// uses-cert: stamp GOLD A969-7A05-3E43-F81E
std::expected<void, DspError> ListeningDesk::settle()
{
    return crossfade_.settle();
}

}  // namespace dsp
