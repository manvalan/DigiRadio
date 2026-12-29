// uses-cert: stamp-file GOLD 6DCB-D694-34BE-A871
/// @file
/// The views of the radio values.

#include "radio_api/tuner_view_map.hpp"

#include <string>

#include "radio/audio_properties.hpp"

namespace radio_api {

namespace {

/// The FM part of a measure.
// uses-cert: stamp GOLD EAD3-123C-CEA4-9E94
api::FmPartView fmPart(const radio::FmSignal& fm)
{
    api::FmPartView part{};
    part.signal.frequencyKhz =
        static_cast<std::uint32_t>(fm.frequency.value());
    part.signal.rssiDbuv = fm.rssi.dbuv;
    part.signal.snrDb = fm.snr.value();
    part.signal.freqOff = fm.carrier.offset;
    return part;
}

/// The DAB part of a measure.
// uses-cert: stamp GOLD 8DE4-033B-5040-D477
api::DabPartView dabPart(const radio::DabSignal& dab)
{
    api::DabPartView part{};
    part.signal.freqIndex = dab.lock.tunedIndex.value();
    part.signal.ficQuality =
        static_cast<std::uint8_t>(dab.fic.quality.value());
    part.signal.cnrDb = dab.levels.cnr.value();
    part.signal.rssiDbuv = dab.levels.rssi.dbuv;
    return part;
}

/// The level of the chip attenuator, which every boot sets to its loudest
/// step; 0 while no application runs.
// uses-cert: stamp GOLD 86EA-2E7A-1FA7-1592
std::uint8_t attenuatorLevel(const radio::RadioBoot& chip)
{
    const radio::ChipVolume level = chip.run == radio::ChipRun::Booted
                                        ? radio::ChipVolume::maximum()
                                        : radio::ChipVolume::muted();
    return static_cast<std::uint8_t>(level.step());
}

/// The text, or nothing when it was not received.
template <typename Text>
// uses-cert: stamp GOLD A40D-4183-74D2-E9B9
std::string textOf(const std::optional<Text>& text)
{
    return text ? std::string(text->view()) : std::string{};
}

/// Adds the measure of the band of the view, and whether it is locked.
// uses-cert: stamp GOLD 684E-2823-77DB-8713
void addMeasure(api::TunerStatusView& view, const radio::RadioHealth& health)
{
    if (view.band == api::TunerBand::Fm && health.fm.has_value()) {
        view.fm = fmPart(*health.fm);
        view.locked =
            health.fm->validity == radio::SignalValidity::Valid;
    }
    if (view.band == api::TunerBand::Dab && health.dab.has_value()) {
        view.dab = dabPart(*health.dab);
        view.locked = health.dab->lock.acquisition ==
                          radio::Acquisition::Acquired;
    }
}

}  // namespace

// uses-cert: stamp GOLD CC9F-009C-30F4-DBE1
api::TunerStatusView statusViewOf(const radio::RadioHealth& health)
{
    api::TunerStatusView view{};
    view.booted = health.chip.run == radio::ChipRun::Booted;
    view.band = health.chip.band == radio::Band::Dab
                    ? api::TunerBand::Dab
                    : api::TunerBand::Fm;
    view.volume = attenuatorLevel(health.chip);
    addMeasure(view, health);
    return view;
}

// uses-cert: stamp GOLD 3A11-97C1-C98C-7FEB
void addProgramme(api::TunerStatusView& view,
                  const radio::ProgrammeMetadata& metadata)
{
    if (!view.dab) {
        return;
    }
    api::DabProgrammeView& programme = view.dab->programme;
    if (metadata.onAir) {
        programme.serviceId = metadata.onAir->serviceId.value();
        programme.componentId = metadata.onAir->componentId.value();
    }
    programme.dynamicLabel = api::UiText{metadata.label.text.text()};
    programme.dlPlus = {api::UiText{metadata.label.item.title.text()},
                        api::UiText{metadata.label.item.artist.text()}};
}

// uses-cert: stamp GOLD 25E4-9D05-1E34-6865
api::FmRdsView rdsViewOf(const radio::RdsSnapshot& rds)
{
    return {.stationName = textOf(rds.name),
            .radiotext = textOf(rds.text),
            .rtPlus = {api::UiText{textOf(rds.item.title)},
                        api::UiText{textOf(rds.item.artist)}},
            .programId = rds.station.programId,
            .alternates = rds.alternates,
            .programmeType = rds.station.programmeType,
            .clockUtc = rds.clock.latest.transform(
                [](const radio::FmTimeReading& read) { return read.utc; })};
}

// uses-cert: stamp GOLD 3FEF-9A2E-A316-FC68
std::vector<api::DabServiceView> serviceViewsOf(
    const radio::ServiceList& list)
{
    std::vector<api::DabServiceView> views;
    for (const radio::DabService& service : list.services()) {
        if (service.componentCount != 0) {
            views.push_back({service.serviceId.value(),
                             service.componentIds.front().value(),
                             std::string(service.name())});
        }
    }
    return views;
}

}  // namespace radio_api
