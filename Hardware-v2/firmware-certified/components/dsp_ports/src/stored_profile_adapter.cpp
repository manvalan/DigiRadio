// uses-cert: stamp-file GOLD BE9C-E402-0370-665F
/// @file
/// The saved audio profile, applied again over the DSP task.

#include "dsp_ports/stored_profile_adapter.hpp"

#include <array>
#include <chrono>
#include <utility>

#include "api/api_constants.hpp"
#include "api/held_source.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "svc/profiled_source.hpp"

namespace dsp_ports {

static_assert(kRouteCommandTimeout + kProfileReplyBound
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "reapply must answer within the reply time of the port");

namespace {

/// Selector input the chip must have for the source.
// uses-cert: stamp GOLD D52D-C259-D182-7446
RoutedInput inputWanted(svc::AudioSource source)
{
    switch (source) {
    case svc::AudioSource::Bluetooth:
        return RoutedInput::Bluetooth;
    case svc::AudioSource::Esp32:
        return RoutedInput::Esp32;
    case svc::AudioSource::Beep:
        return RoutedInput::Beep;
    case svc::AudioSource::Fm:
    case svc::AudioSource::Dab:
        break;
    }
    return RoutedInput::Tuner;
}

/// What the HTTP layer is told about a refused route.
// uses-cert: stamp GOLD 15FD-4DED-68E1-BCB4
api::PortFailure failureOfRoute(svc::SourceError cause)
{
    if (cause == svc::SourceError::AnalogOff) {
        return api::PortFailure::AnalogOff;
    }
    return api::heldFailureOf(cause).value_or(api::PortFailure::Unavailable);
}

/// What the HTTP layer is told about a sound that was not written.
/// What the HTTP layer is told about each sink error that is not a hold,
/// in the order of svc::SinkError.
constexpr auto kSoundFailures = std::to_array<api::PortFailure>({
    api::PortFailure::AnalogOff, api::PortFailure::NotBooted,
    api::PortFailure::Timeout, api::PortFailure::Unavailable,
    api::PortFailure::Rejected});

static_assert(kSoundFailures.size()
                  == std::to_underlying(svc::SinkError::HeldStopping),
              "every sink error before the holds needs its failure");

/// What the HTTP layer is told about a refused profile: a hold keeps its
/// reason.
// uses-cert: stamp GOLD 42A9-6408-2B4A-FB14
api::PortFailure failureOfSound(svc::SinkError cause)
{
    if (const auto held = api::heldFailureOf(cause)) {
        return *held;
    }
    return kSoundFailures[std::to_underlying(cause)];
}

}  // namespace

// uses-cert: stamp GOLD FE86-31DF-25D5-2978
std::expected<void, api::PortFailure> StoredProfileAdapter::reapply()
{
    return ready().and_then([this] {
        // Held to the end: no change of source runs between the two writes.
        const svc::SourceHold held = ports_.source.hold();
        return restoreRoute(held.current).and_then([this, &held] {
            return restoreSound(held.current);
        });
    });
}

/// Whether the last status lets a command be carried out.
// uses-cert: stamp GOLD E200-A3C6-E404-2BE7
std::expected<void, api::PortFailure> StoredProfileAdapter::ready() const
{
    const dsp::DspState state = ports_.snapshot.latest().state;
    if (state == dsp::DspState::AnalogOff) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    if (state != dsp::DspState::Running) {
        return std::unexpected(api::PortFailure::NotBooted);
    }
    return {};
}

/// Writes the selector only when the chip is not known to have the source.
// uses-cert: stamp GOLD 05F2-4457-2282-4DF6
std::expected<void, api::PortFailure> StoredProfileAdapter::restoreRoute(
    svc::AudioSource source)
{
    if (ports_.routed.routedInput() == inputWanted(source)) {
        return {};
    }
    return ports_.route.route(source).transform_error(failureOfRoute);
}

/// The beep has no saved sound.
// uses-cert: stamp GOLD 42B9-9ADB-B295-C58E
std::expected<void, api::PortFailure> StoredProfileAdapter::restoreSound(
    svc::AudioSource source)
{
    const auto profiled = svc::profiledSource(source);
    if (!profiled) {
        return {};
    }
    return ports_.sink.apply(*profiled, ports_.book.profileOf(*profiled))
        .transform_error(failureOfSound);
}

}  // namespace dsp_ports
