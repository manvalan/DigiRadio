// uses-cert: stamp-file GOLD CDA7-2CB3-8A05-5E83
/// @file
/// Translation of a saved target into requests of the tuner.

#include "api/station_recall.hpp"

#include <cstdint>
#include <variant>

namespace api {

namespace {

/// The recall of an FM frequency.
// uses-cert: stamp GOLD C983-94A4-F7E5-7D44
StationRecall fmRecall(std::uint32_t khz)
{
    TuneRequest tune;
    tune.band = TunerBand::Fm;
    tune.frequencyKhz = khz;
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
// uses-cert: stamp GOLD 518B-1CAC-D29B-4104
StationRecall dabRecall(const svc::DabTarget &target)
{
    TuneRequest tune;
    tune.band = TunerBand::Dab;
    tune.freqIndex = target.freqIndex;
    return StationRecall{tune, programmeOf(target)};
}

}  // namespace

// uses-cert: stamp GOLD A8CC-8F1B-171E-8EEE
StationRecall recallOf(const svc::TuneTarget &target)
{
    if (const auto *dab = std::get_if<svc::DabTarget>(&target)) {
        return dabRecall(*dab);
    }
    return fmRecall(std::get<std::uint32_t>(target));
}

}  // namespace api
