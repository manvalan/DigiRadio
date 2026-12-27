// uses-cert: stamp-file GOLD E8F5-E322-1F78-ED62
/// @file
/// The curve that plays and the presets of the user.

#include "api/api_constants.hpp"
#include "dsp_ports/equalizer_adapter.hpp"

#include <cstddef>
#include <variant>

#include "dsp/curve_boost.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

static_assert(kCurveCommandTimeout + kCurveConfirmTimeout
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "a curve must answer within the reply time of the port");

// uses-cert: stamp GOLD D41A-0005-332A-4CED
dsp::UserPresetSlot slotAt(std::size_t place)
{
    return *dsp::UserPresetSlot::make(static_cast<std::uint8_t>(
        place + dsp::UserPresetSlotRange::kMin));
}

/// Whether a running chip plays that curve as that preset, as last
/// published.
// uses-cert: stamp GOLD 456B-BBF7-7918-3930
bool plays(const DeskLink& link, const dsp::EqCurve& curve,
           const std::optional<dsp::PresetId>& preset)
{
    const auto playing = link.snapshot.sound();
    return link.snapshot.latest().state == dsp::DspState::Running && playing
        && playing->curve == curve && playing->preset == preset;
}

}  // namespace

// uses-cert: stamp GOLD 01EF-96D3-DB62-2A9A
api::EqualizerView EqualizerAdapter::view() const
{
    const dsp::PlayingSound playing = playingOf(desk_);
    api::EqualizerView view{playing.preset, playing.curve,
                            dsp::largestBoost(playing.curve), {}};
    for (std::size_t at = 0; at < view.user.size(); ++at) {
        const auto held = presets_.load(slotAt(at));
        if (held && *held) {
            view.user[at] = (*held)->name;
        }
    }
    const auto* slot = view.active
        ? std::get_if<dsp::UserPresetSlot>(&*view.active)
        : nullptr;
    if (slot && presets_.condition(*slot) == StoredCondition::Empty) {
        view.active.reset();
    }
    return view;
}

// uses-cert: stamp GOLD 365B-235D-7F24-DF7D
Answer EqualizerAdapter::recall(const dsp::PresetId& preset)
{
    return curveOf(preset).and_then(
        [this, &preset](const dsp::EqCurve& curve) {
            return play(curve, preset);
        });
}

// uses-cert: stamp GOLD DE3A-BE91-8EBB-9089
Answer EqualizerAdapter::shape(const dsp::EqCurve& curve)
{
    return play(curve, std::nullopt);
}

// uses-cert: stamp GOLD 4A91-6C9D-C309-1C23
Answer EqualizerAdapter::save(
    dsp::UserPresetSlot slot, const dsp::PresetName& name)
{
    return readyOf(desk_).and_then([this, slot, &name]() -> Answer {
        if (!presets_.save(slot, {name, playingOf(desk_).curve})) {
            return std::unexpected(api::SoundRefusal::StoreFailed);
        }
        return {};
    });
}

// uses-cert: stamp GOLD A980-83BB-3DF7-F306
Answer EqualizerAdapter::clear(dsp::UserPresetSlot slot)
{
    return curveOf(slot).and_then(
        [this, slot](const dsp::EqCurve&) -> Answer {
            if (!presets_.clear(slot)) {
                return std::unexpected(api::SoundRefusal::StoreFailed);
            }
            return {};
        });
}

// uses-cert: stamp GOLD 715B-0564-62A5-9816
std::expected<dsp::EqCurve, api::SoundRefusal> EqualizerAdapter::curveOf(
    const dsp::PresetId& preset) const
{
    if (const auto* factory = std::get_if<dsp::FactoryPreset>(&preset)) {
        return dsp::factoryCurve(*factory);
    }
    const auto held = presets_.load(std::get<dsp::UserPresetSlot>(preset));
    if (!held) {
        return std::unexpected(api::SoundRefusal::StoreFailed);
    }
    if (!*held) {
        return std::unexpected(api::SoundRefusal::UnknownPreset);
    }
    return (*held)->curve;
}

// uses-cert: stamp GOLD 0AB4-6266-3DC0-7DC1
Answer EqualizerAdapter::play(
    const dsp::EqCurve& curve, std::optional<dsp::PresetId> preset)
{
    return readyOf(desk_).and_then([this, &curve, &preset] {
        return carryOutAndConfirm(desk_.mailbox,
            dsp::mixer::MixCommand{dsp::mixer::ShapeEq{curve, preset}},
            kCurveCommandTimeout,
            {[this, &curve, &preset] { return plays(desk_, curve, preset); },
             kCurveConfirmTimeout})
            .transform_error(soundRefusalFor);
    });
}

}  // namespace dsp_ports
