// uses-cert: stamp-file GOLD 8B1E-28BE-F22D-6AA9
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
// uses-cert: stamp GOLD 6ECC-2B97-F70D-83E1
api::FmStationHit fmHitOf(const radio::FoundFm& station)
{
    return {.frequency = station.frequency.frequency(),
            .rssi = core::Level<core::dBuV>{station.rssi.dbuv},
            .snr = station.snr,
            .stationName = std::string(station.name.text())};
}

/// Where a published DAB service is.
// uses-cert: stamp GOLD F967-5308-D1F8-8551
api::DabAddress addressOf(const radio::FoundDab& service)
{
    return {api::DabChannelNumber{service.channel.index().value()},
            api::DabServiceNumber{service.serviceId.value()},
            api::DabComponentNumber{service.componentId.value()}};
}

/// A published DAB service as the port answers it.
// uses-cert: stamp GOLD 53B7-DED2-2C3D-8CFB
api::DabStationHit dabHitOf(const radio::FoundDab& service)
{
    return {.frequency = service.channel.frequency(),
            .channel = std::string(service.channel.name()),
            .address = addressOf(service),
            .stationName = std::string(service.name.text())};
}

/// A point of the spectrum as the port answers it.
// uses-cert: stamp GOLD 77EF-3685-30D8-49AF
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
// uses-cert: stamp GOLD 634C-1A12-275C-752D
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
// uses-cert: stamp GOLD 6179-F521-5317-3FC8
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
// uses-cert: stamp GOLD 2E73-81EE-9E88-2F93
api::TunerBand bandOf(radio::Band band) noexcept
{
    return band == radio::Band::Dab ? api::TunerBand::Dab
                                    : api::TunerBand::Fm;
}

/// Puts the FM station found in the outcome.
// uses-cert: stamp GOLD 2687-3DE0-A9BA-FD12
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
// uses-cert: stamp GOLD 1E05-AE18-BE95-0FF4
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

// uses-cert: stamp GOLD 1CB3-DA97-BDCF-075A
std::vector<api::FmStationHit> fmHitsOf(const radio::IScanSource& source)
{
    return collect<api::FmStationHit, radio::FoundFm>(
        [&](std::size_t from, auto& out) { return source.copyFm(from, out); },
        fmHitOf);
}

// uses-cert: stamp GOLD 9520-6136-3B0C-DCCD
std::vector<api::DabStationHit> dabHitsOf(const radio::IScanSource& source)
{
    return collect<api::DabStationHit, radio::FoundDab>(
        [&](std::size_t from, auto& out) {
            return source.copyDab(from, out);
        },
        dabHitOf);
}

// uses-cert: stamp GOLD D493-A53D-E83C-AA3A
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

// uses-cert: stamp GOLD BA21-DD49-71C6-8921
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
