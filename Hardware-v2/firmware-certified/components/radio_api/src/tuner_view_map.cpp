// uses-cert: stamp-file GOLD CD4D-8013-E91D-6446
/// @file
/// The views of the radio values.

#include "radio_api/tuner_view_map.hpp"

#include <string>

#include "radio/audio_properties.hpp"

namespace radio_api {

namespace {

/// The FM part of a measure.
// uses-cert: stamp GOLD 3219-C616-E316-C64A
api::FmPartView fmPart(const radio::FmSignal& fm)
{
    api::FmPartView part{};
    part.signal.frequencyKhz =
        static_cast<std::uint32_t>(fm.frequency.value());
    part.signal.rssiDbuv = fm.rssiDbuv;
    part.signal.snrDb = fm.snr.value();
    part.signal.freqOff = fm.freqOffset;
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

/// The level of the chip attenuator, which every boot sets to its loudest
/// step; 0 while no application runs.
// uses-cert: stamp GOLD C916-9659-88F5-C79F
std::uint8_t attenuatorLevel(const radio::RadioBoot& chip)
{
    const radio::ChipVolume level = chip.booted ? radio::ChipVolume::maximum()
                                                : radio::ChipVolume::muted();
    return static_cast<std::uint8_t>(level.step());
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

// uses-cert: stamp GOLD DE11-97B8-2752-E7CF
api::TunerStatusView statusViewOf(const radio::RadioHealth& health)
{
    api::TunerStatusView view{};
    view.booted = health.chip.booted;
    view.band = health.chip.band == radio::RadioBand::Dab
                    ? api::TunerBand::Dab
                    : api::TunerBand::Fm;
    view.volume = attenuatorLevel(health.chip);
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
