// uses-cert: stamp-file GOLD 4CF6-45B8-2D44-80B0
/// @file
/// The views of the radio values.

#include "radio_api/tuner_view_map.hpp"

#include <string>

namespace radio_api {

namespace {

/// The FM part of a measure.
// uses-cert: stamp GOLD 2FAD-3D3D-F9AE-AD2A
api::FmPartView fmPart(const radio::FmSignal& fm)
{
    api::FmPartView part{};
    part.signal.frequencyKhz = fm.frequencyKhz;
    part.signal.rssiDbuv = fm.rssiDbuv;
    part.signal.snrDb = fm.snrDb;
    part.signal.freqOffPpm = fm.freqOffsetPpm;
    return part;
}

/// The DAB part of a measure.
// uses-cert: stamp GOLD D570-EF37-E508-0662
api::DabPartView dabPart(const radio::DabSignal& dab)
{
    api::DabPartView part{};
    part.signal.freqIndex = dab.lock.tunedIndex;
    part.signal.ficQuality = dab.fic.quality;
    part.signal.cnrDb = dab.levels.cnr;
    part.signal.rssiDbuv = dab.levels.rssi;
    return part;
}

/// Adds the measure of the band of the view, and whether it is locked.
// uses-cert: stamp GOLD 3848-A901-ABB0-EF39
void addMeasure(api::TunerStatusView& view, const radio::RadioHealth& health)
{
    if (view.band == api::TunerBand::Fm && health.fm.has_value()) {
        view.fm = fmPart(*health.fm);
        view.locked = health.fm->valid;
    }
    if (view.band == api::TunerBand::Dab && health.dab.has_value()) {
        view.dab = dabPart(*health.dab);
        view.locked = health.dab->lock.acquired;
    }
}

}  // namespace

// uses-cert: stamp GOLD FBEE-F4F1-B0F0-D100
api::TunerStatusView statusViewOf(const radio::RadioHealth& health)
{
    api::TunerStatusView view{};
    view.booted = health.chip.booted;
    view.band = health.chip.band == radio::RadioBand::Dab
                    ? api::TunerBand::Dab
                    : api::TunerBand::Fm;
    addMeasure(view, health);
    return view;
}

// uses-cert: stamp GOLD 64E6-8542-B9CB-45CF
std::vector<api::DabServiceView> serviceViewsOf(
    const radio::ServiceList& list)
{
    std::vector<api::DabServiceView> views;
    for (const radio::DabService& service : list.services()) {
        if (service.componentCount != 0) {
            views.push_back({service.serviceId, service.componentIds.front(),
                             std::string(service.name())});
        }
    }
    return views;
}

}  // namespace radio_api
