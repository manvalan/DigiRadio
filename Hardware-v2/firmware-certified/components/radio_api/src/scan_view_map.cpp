// uses-cert: stamp-file GOLD 0CD3-AE4F-0B1C-8CA5
/// @file
/// From the published scan data to the views.

#include "radio_api/scan_view_map.hpp"

#include <array>
#include <optional>
#include <string>

#include "radio_api/scan_limit_constants.hpp"

namespace radio_api {

namespace {

/// One FM station.
// uses-cert: stamp GOLD CBB0-794E-7E01-F111
api::FmStationView fmViewOf(const radio::FoundFm& station)
{
    return {.frequency = station.frequency.frequency(),
            .rssi = api::SignalDbuv{station.rssi.dbuv},
            .snr = station.snr,
            .name = std::string(station.name.text())};
}

/// One DAB service.
// uses-cert: stamp GOLD 6172-FD1D-DCFD-6F73
api::DabStationView dabViewOf(const radio::FoundDab& service)
{
    return {.frequency = service.channel.frequency(),
            .channel = std::string(service.channel.name()),
            .freqIndex = core::Id<api::FreqIndexTag>{
                service.channel.index().value()},
            .serviceId = core::Id<api::FoundServiceTag>{
                service.serviceId.value()},
            .componentId = core::Id<api::FoundComponentTag>{
                service.componentId.value()},
            .name = std::string(service.name.text())};
}

/// One point of the spectrum.
// uses-cert: stamp GOLD F04B-5645-0F60-49C5
api::SpectrumPointView pointViewOf(const radio::SpectrumPoint& point)
{
    api::SpectrumPointView view{.frequency = point.frequency,
                                .rssi = api::SignalDbuv{point.rssi.dbuv},
                                .snr = point.snr};
    if (point.channel && point.dab) {
        view.dab = api::DabPointView{std::string(point.channel->name()),
                                     point.dab->cnr, point.dab->ficQuality};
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

/// The station of the list a Find stopped on.
// uses-cert: stamp GOLD 50DE-5C04-70A3-3EA9
void addMatch(const radio::IScanSource& source, std::size_t place,
              api::SearchView& view)
{
    std::array<std::optional<radio::FoundFm>, 1> fm{};
    std::array<std::optional<radio::FoundDab>, 1> dab{};
    if (view.band == api::TunerBand::Fm && source.copyFm(place, fm) != 0) {
        view.fm = fmViewOf(*fm.front());
    }
    if (view.band == api::TunerBand::Dab && source.copyDab(place, dab) != 0) {
        view.dab = dabViewOf(*dab.front());
    }
}

}  // namespace

// uses-cert: stamp GOLD B2D9-6753-FEE3-3C63
std::vector<api::FmStationView> fmViewsOf(const radio::IScanSource& source)
{
    return collect<api::FmStationView, radio::FoundFm>(
        [&](std::size_t from, auto& out) { return source.copyFm(from, out); },
        fmViewOf);
}

// uses-cert: stamp GOLD B3CE-BAFC-846B-6430
std::vector<api::DabStationView> dabViewsOf(const radio::IScanSource& source)
{
    return collect<api::DabStationView, radio::FoundDab>(
        [&](std::size_t from, auto& out) {
            return source.copyDab(from, out);
        },
        dabViewOf);
}

// uses-cert: stamp GOLD 777B-C0A1-CB49-73CC
api::SpectrumView spectrumViewOf(const radio::IScanSource& source)
{
    const radio::ScanReport report = source.report();
    if (report.kind != radio::ScanKind::Spectrum) {
        return {};
    }
    return {.state = stateOf(report.state),
            .band = bandOf(report.band),
            .progress = report.progress,
            .points = collect<api::SpectrumPointView, radio::SpectrumPoint>(
                [&](std::size_t from, auto& out) {
                    return source.copyPoints(from, out);
                },
                pointViewOf)};
}

// uses-cert: stamp GOLD 3C79-1989-26FA-F96A
api::SearchView searchViewOf(const radio::IScanSource& source,
                             const radio::ScanReport& report)
{
    api::SearchView view{.band = bandOf(report.band),
                         .steps = report.tally.steps};
    if (report.tally.match) {
        addMatch(source, *report.tally.match, view);
    }
    return view;
}

}  // namespace radio_api
