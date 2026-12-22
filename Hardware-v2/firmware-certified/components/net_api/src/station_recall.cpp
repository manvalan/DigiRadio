// uses-cert: stamp-file GOLD 948A-7F48-D51C-E860
/// @file
/// Translation of a saved target into requests of the tuner.

#include "api/station_recall.hpp"

#include <cstdint>
#include <variant>

namespace api {

namespace {

/// The recall of an FM frequency.
// uses-cert: stamp GOLD F827-54D3-4738-C5B9
StationRecall fmRecall(core::Frequency<core::kHz> frequency)
{
    TuneRequest tune;
    tune.band = TunerBand::Fm;
    tune.frequencyKhz = static_cast<std::uint32_t>(frequency.value());
    return StationRecall{tune, std::nullopt};
}

/// The programme of a DAB target, when it is fully named.
// uses-cert: stamp GOLD 6457-AD37-5CAB-85EA
std::optional<PlayRequest> programmeOf(const svc::DabTarget &target)
{
    if (!target.serviceId || !target.componentId) {
        return std::nullopt;
    }
    return PlayRequest{*target.serviceId, *target.componentId};
}

/// The recall of a DAB target.
// uses-cert: stamp GOLD F1B3-2921-3A18-06CC
StationRecall dabRecall(const svc::DabTarget &target)
{
    TuneRequest tune;
    tune.band = TunerBand::Dab;
    tune.freqIndex = target.channel.index();
    return StationRecall{tune, programmeOf(target)};
}

}  // namespace

// uses-cert: stamp GOLD B85F-E3AE-42AA-CD0F
StationRecall recallOf(const svc::TuneTarget &target)
{
    if (const auto *dab = std::get_if<svc::DabTarget>(&target)) {
        return dabRecall(*dab);
    }
    return fmRecall(std::get<core::Frequency<core::kHz>>(target));
}

}  // namespace api
