// uses-cert: stamp-file GOLD 1F91-E6CD-7AE7-E127
/// @file
/// Translation of a saved target into requests of the tuner.

#include "api/station_recall.hpp"

#include <cstdint>
#include <variant>

#include "radio/dab_channel.hpp"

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
// uses-cert: stamp GOLD 2D49-61BE-D8FF-9B15
StationRecall dabRecall(const svc::DabTarget &target)
{
    TuneRequest tune;
    tune.band = TunerBand::Dab;
    tune.freqIndex = target.channel.index().value();
    return StationRecall{tune, programmeOf(target)};
}

/// The target when a station could hold it.
// uses-cert: stamp GOLD E8F0-DBB4-A5B4-B545
std::optional<svc::TuneTarget> checked(const svc::TuneTarget &target)
{
    if (!svc::checkTuneTarget(target)) {
        return std::nullopt;
    }
    return target;
}

/// The ensemble of a DAB request, without its service.
// uses-cert: stamp GOLD 3DC7-6EFE-3293-8720
std::optional<svc::TuneTarget> ensembleOf(const TuneRequest &tune)
{
    const auto channel = radio::DabChannel::fromIndex(tune.freqIndex);
    if (!channel) {
        return std::nullopt;
    }
    return checked(svc::DabTarget{*channel});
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

// uses-cert: stamp GOLD 1EE8-77DB-BCFE-3EB0
std::optional<svc::TuneTarget> targetOf(const TuneRequest &tune)
{
    if (tune.band == TunerBand::Dab) {
        return ensembleOf(tune);
    }
    return checked(core::Frequency<core::kHz>{
        static_cast<std::int32_t>(tune.frequencyKhz)});
}

}  // namespace api
