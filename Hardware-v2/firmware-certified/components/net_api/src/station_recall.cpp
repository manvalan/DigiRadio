// uses-cert: stamp-file GOLD 49CC-D091-F197-3C3E
/// @file
/// Translation of a saved target into requests of the tuner.

#include "api/station_recall.hpp"

#include <cstdint>
#include <variant>

#include "radio/dab_channel.hpp"

namespace api {

namespace {

/// The recall of an FM frequency.
// uses-cert: stamp GOLD 38AE-BC10-B6A8-9C27
StationRecall fmRecall(core::Frequency<core::kHz> frequency)
{
    TuneRequest tune;
    tune.band = TunerBand::Fm;
    tune.frequencyKhz = static_cast<std::uint32_t>(frequency.value());
    return StationRecall{tune, std::nullopt};
}

/// The programme of a DAB target, when it is fully named.
// uses-cert: stamp GOLD 0C69-3A03-EE67-A968
std::optional<PlayRequest> programmeOf(const svc::DabTarget &target)
{
    if (!target.serviceId || !target.componentId) {
        return std::nullopt;
    }
    return PlayRequest{*target.serviceId, *target.componentId};
}

/// The recall of a DAB target.
// uses-cert: stamp GOLD 3B90-5AED-4972-352B
StationRecall dabRecall(const svc::DabTarget &target)
{
    TuneRequest tune;
    tune.band = TunerBand::Dab;
    tune.freqIndex = target.channel.index().value();
    return StationRecall{tune, programmeOf(target)};
}

/// The target when a station could hold it.
// uses-cert: stamp GOLD 16FD-D3C6-E8DE-BB59
std::optional<svc::TuneTarget> checked(const svc::TuneTarget &target)
{
    if (!svc::checkTuneTarget(target)) {
        return std::nullopt;
    }
    return target;
}

/// The ensemble of a DAB request, without its service.
// uses-cert: stamp GOLD AFF6-9CAD-6F05-EE46
std::optional<svc::TuneTarget> ensembleOf(const TuneRequest &tune)
{
    const auto channel = radio::DabChannel::fromIndex(tune.freqIndex);
    if (!channel) {
        return std::nullopt;
    }
    return checked(svc::DabTarget{*channel});
}

}  // namespace

// uses-cert: stamp GOLD F012-917C-1B77-BA22
StationRecall recallOf(const svc::TuneTarget &target)
{
    if (const auto *dab = std::get_if<svc::DabTarget>(&target)) {
        return dabRecall(*dab);
    }
    return fmRecall(std::get<core::Frequency<core::kHz>>(target));
}

// uses-cert: stamp GOLD F874-E902-3735-3AAA
std::optional<svc::TuneTarget> targetOf(const TuneRequest &tune)
{
    if (tune.band == TunerBand::Dab) {
        return ensembleOf(tune);
    }
    return checked(core::Frequency<core::kHz>{
        static_cast<std::int32_t>(tune.frequencyKhz)});
}

}  // namespace api
