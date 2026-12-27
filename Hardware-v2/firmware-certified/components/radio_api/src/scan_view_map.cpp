// uses-cert: stamp-file GOLD 7AF9-F244-37B2-A64F
/// @file
/// From the published scan data to the views.

#include "radio_api/scan_view_map.hpp"

#include <array>
#include <optional>
#include <string>

#include "radio_api/scan_limit_constants.hpp"

namespace radio_api {

namespace {

/// A published FM station as the port answers it.
// uses-cert: stamp GOLD 492D-B17F-BA6D-0C8E
api::FmStationHit fmHitOf(const radio::FoundFm& station)
{
    return {.frequency = station.frequency.frequency(),
            .rssi = core::Level<core::dBuV>{station.rssi.dbuv},
            .snr = station.snr,
            .stationName = std::string(station.name.text())};
}

/// Where a published DAB service is.
// uses-cert: stamp GOLD 4A2B-900E-5BB1-318F
api::DabAddress addressOf(const radio::FoundDab& service)
{
    return {api::DabChannelNumber{service.channel.index().value()},
            api::DabServiceNumber{service.serviceId.value()},
            api::DabComponentNumber{service.componentId.value()}};
}

/// Whether the list a service came from was whole.
// uses-cert: stamp GOLD B986-D9A0-7FB9-0D9E
api::ScanCompleteness listOf(const radio::FoundDab& service) noexcept
{
    return service.list == radio::ListWait::TimedOut
               ? api::ScanCompleteness::Incomplete
               : api::ScanCompleteness::Complete;
}

/// A published DAB service as the port answers it.
// uses-cert: stamp GOLD 2D24-879F-91B4-14CA
api::DabStationHit dabHitOf(const radio::FoundDab& service)
{
    return {.frequency = service.channel.frequency(),
            .channel = std::string(service.channel.name()),
            .address = addressOf(service),
            .stationName = std::string(service.name.text()),
            .list = listOf(service)};
}

/// A point of the spectrum as the port answers it.
// uses-cert: stamp GOLD 94AC-61EF-4EA9-AEEF
api::SpectrumPoint pointViewOf(const radio::SpectrumPoint& point)
{
    api::SpectrumPoint view{.frequency = point.frequency,
                            .level = core::Level<core::dBuV>{point.rssi.dbuv},
                            .snr = point.snr};
    if (point.channel && point.dab) {
        view.channel = std::string(point.channel->name());
        view.cnr = point.dab->cnr;
        view.ficQuality = point.dab->ficQuality;
    }
    return view;
}

/// Every entry a copy function gives, mapped.
template <typename View, typename Entry, typename Copy, typename Map>
// uses-cert: stamp GOLD 5F78-7B17-493C-EF12
std::vector<View> collect(Copy copy, Map map)
{
    std::array<std::optional<Entry>, kScanCopyChunk> chunk{};
    std::vector<View> views;
    std::size_t got = copy(views.size(), chunk);
    while (got != 0) {
        for (std::size_t each = 0; each < got; ++each) {
            views.push_back(map(*chunk[each]));
        }
        got = copy(views.size(), chunk);
    }
    return views;
}

/// The state member of a published state.
// uses-cert: stamp GOLD 8D8B-02FD-9851-8E74
api::SpectrumState stateOf(radio::ScanState state) noexcept
{
    switch (state) {
        case radio::ScanState::Running:
            return api::SpectrumState::Running;
        case radio::ScanState::Done:
            return api::SpectrumState::Done;
        case radio::ScanState::Failed:
            return api::SpectrumState::Failed;
        default:
            return api::SpectrumState::Idle;
    }
}

/// The band member.
// uses-cert: stamp GOLD 9F01-410A-FFAA-A4A0
api::TunerBand bandOf(radio::Band band) noexcept
{
    return band == radio::Band::Dab ? api::TunerBand::Dab
                                    : api::TunerBand::Fm;
}

/// Puts the FM station found in the outcome.
// uses-cert: stamp GOLD 4F09-0CE6-2699-166A
void addFm(const radio::IScanSource& source, std::size_t place,
           api::ScanOutcome& outcome)
{
    std::array<std::optional<radio::FoundFm>, 1> found{};
    if (source.copyFm(place, found) == 0) {
        return;
    }
    const api::FmStationHit hit = fmHitOf(*found.front());
    outcome.match = api::ScanMatch::Found;
    outcome.frequency = hit.frequency;
    outcome.stationName = hit.stationName;
}

/// Puts the DAB service found in the outcome.
// uses-cert: stamp GOLD 58AE-676A-3E96-354A
void addDab(const radio::IScanSource& source, std::size_t place,
            api::ScanOutcome& outcome)
{
    std::array<std::optional<radio::FoundDab>, 1> found{};
    if (source.copyDab(place, found) == 0) {
        return;
    }
    const api::DabStationHit hit = dabHitOf(*found.front());
    outcome.match = api::ScanMatch::Found;
    outcome.frequency = hit.frequency;
    outcome.dab = hit.address;
    outcome.stationName = hit.stationName;
}

}  // namespace

// uses-cert: stamp GOLD D151-3605-62F5-743D
std::vector<api::FmStationHit> fmHitsOf(const radio::IScanSource& source)
{
    return collect<api::FmStationHit, radio::FoundFm>(
        [&](std::size_t from, auto& out) { return source.copyFm(from, out); },
        fmHitOf);
}

// uses-cert: stamp GOLD 2B02-2B9F-409A-0996
std::vector<api::DabStationHit> dabHitsOf(const radio::IScanSource& source)
{
    return collect<api::DabStationHit, radio::FoundDab>(
        [&](std::size_t from, auto& out) {
            return source.copyDab(from, out);
        },
        dabHitOf);
}

// uses-cert: stamp GOLD F6EE-FB7C-3639-B340
api::SpectrumView spectrumViewOf(const radio::IScanSource& source)
{
    const radio::ScanReport report = source.report();
    if (report.kind != radio::ScanKind::Spectrum) {
        return {};
    }
    return {.state = stateOf(report.state),
            .band = bandOf(report.band),
            .progress = report.progress,
            .points = collect<api::SpectrumPoint, radio::SpectrumPoint>(
                [&](std::size_t from, auto& out) {
                    return source.copyPoints(from, out);
                },
                pointViewOf)};
}

// uses-cert: stamp GOLD 63CB-8F68-B7C7-D4BB
api::ScanOutcome outcomeOf(const radio::IScanSource& source,
                           const radio::ScanReport& report)
{
    api::ScanOutcome outcome{
        .band = bandOf(report.band),
        .steps = api::ScanStepCount{
            static_cast<std::uint32_t>(report.tally.steps)}};
    if (report.tally.match && outcome.band == api::TunerBand::Fm) {
        addFm(source, *report.tally.match, outcome);
    }
    if (report.tally.match && outcome.band == api::TunerBand::Dab) {
        addDab(source, *report.tally.match, outcome);
    }
    return outcome;
}

}  // namespace radio_api
