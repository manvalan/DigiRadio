// uses-cert: stamp-file GOLD B94B-79FA-190D-7F61
/// @file
/// The JSON of the tuner status, member by member in the legacy order.

#include "api/tuner_codec.hpp"

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "json_optional.hpp"

namespace api {

namespace {

/// Adds the tags as a nested object when there is at least one.
// uses-cert: stamp GOLD 4483-11C6-24D5-3E4C
void addTags(JsonBuilder &object, std::string_view name,
             const ItemTagsView &tags)
{
    if (tags.title.empty() && tags.artist.empty()) {
        return;
    }
    JsonBuilder nested;
    addFilled(nested, keys::kTitle, tags.title.view());
    addFilled(nested, keys::kArtist, tags.artist.view());
    object.addObject(name, nested);
}

/// Adds the measures of the FM signal.
// uses-cert: stamp GOLD 3951-EEC9-B2EC-ADD0
void addFmSignal(JsonBuilder &fm, const FmSignalView &signal)
{
    fm.addUnsigned(keys::kFrequencyKhz, signal.frequencyKhz);
    addKnown(fm, keys::kRssiDbuv, signal.rssiDbuv);
    addKnown(fm, keys::kSnrDb, signal.snrDb);
    addKnown(fm, keys::kFreqoffPpm,
             signal.freqOff.transform(
                 [](auto offset) { return offset.value(); }));
    if (signal.stereo) {
        fm.addBool(keys::kStereo, JsonBool{*signal.stereo});
    }
}

/// Adds the list of alternate frequencies when there is one.
// uses-cert: stamp GOLD 8079-60CF-D7D3-301E
void addAlternates(JsonBuilder &fm, const radio::AfList &alternates)
{
    if (alternates.size() == 0) {
        return;
    }
    JsonArrayBuilder list;
    for (std::size_t i = 0; i < alternates.size(); ++i) {
        list.addSigned(alternates.at(i).value());
    }
    fm.addArray(keys::kAfKhz, list);
}

/// Adds the programme type and the clock time of the station.
// uses-cert: stamp GOLD 6BA0-33DB-CD92-3B21
void addFmTypeAndClock(JsonBuilder &fm, const FmRdsView &rds)
{
    addKnown(fm, keys::kPty,
             rds.programmeType.transform(
                 [](radio::ProgrammeType type) { return type.value(); }));
    addKnown(fm, keys::kCtUtc,
             rds.clockUtc.transform([](radio::UtcTime utc) {
                 return utc.fromOrigin().value();
             }));
}

/// Adds what the RDS says.
// uses-cert: stamp GOLD 3555-A169-CCE4-B5B3
void addFmRds(JsonBuilder &fm, const FmRdsView &rds)
{
    addFilled(fm, keys::kStationName, rds.stationName);
    addFilled(fm, keys::kRadiotext, rds.radiotext);
    addTags(fm, keys::kRtPlus, rds.rtPlus);
    addKnown(fm, keys::kPi,
             rds.programId.transform(
                 [](radio::RdsProgramId id) { return id.value(); }));
    addAlternates(fm, rds.alternates);
    addFmTypeAndClock(fm, rds);
}

/// Adds the measures of the DAB signal.
// uses-cert: stamp GOLD 3235-47DE-9C33-E139
void addDabSignal(JsonBuilder &dab, const DabSignalView &signal)
{
    dab.addUnsigned(keys::kFreqIndex, signal.freqIndex);
    addKnown(dab, keys::kFicQuality, signal.ficQuality);
    addKnown(dab, keys::kCnrDb, signal.cnrDb);
    addKnown(dab, keys::kRssiDbuv, signal.rssiDbuv);
}

/// Adds the programme on air.
// uses-cert: stamp GOLD 2C77-3655-A5CD-7E0B
void addDabProgramme(JsonBuilder &dab, const DabProgrammeView &programme)
{
    addKnown(dab, keys::kPlayingServiceId, programme.serviceId);
    addKnown(dab, keys::kPlayingComponentId, programme.componentId);
    addFilled(dab, keys::kDynamicLabel, programme.dynamicLabel.view());
    addTags(dab, keys::kDlPlus, programme.dlPlus);
    addKnown(dab, keys::kSlideId, programme.slideId);
}

/// The FM object of a part that is known.
// uses-cert: stamp GOLD 7143-7F45-F598-188B
JsonBuilder partObject(const FmPartView &part)
{
    JsonBuilder fm;
    addFmSignal(fm, part.signal);
    addFmRds(fm, part.rds);
    return fm;
}

/// The DAB object of a part that is known.
// uses-cert: stamp GOLD DC9C-C168-EF5E-8983
JsonBuilder partObject(const DabPartView &part)
{
    JsonBuilder dab;
    addDabSignal(dab, part.signal);
    addDabProgramme(dab, part.programme);
    return dab;
}

/// Adds the object of a part, or null.
template <typename Part>
// uses-cert: stamp GOLD 8130-3C77-23AD-66CC
void addPart(JsonBuilder &body, std::string_view name,
             const std::optional<Part> &part)
{
    if (part) {
        body.addObject(name, partObject(*part));
    } else {
        body.addNull(name);
    }
}

/// Adds the part of the active band, then null for the other one.
// uses-cert: stamp GOLD D73E-F419-FB81-B137
void addParts(JsonBuilder &body, const TunerStatusView &status)
{
    if (status.band == TunerBand::Dab) {
        addPart(body, keys::kDab, status.dab);
        body.addNull(keys::kFm);
    } else {
        addPart(body, keys::kFm, status.fm);
        body.addNull(keys::kDab);
    }
}

}  // namespace

// uses-cert: stamp GOLD BC08-727C-58D7-AC00
std::string serializeTunerStatus(const TunerStatusView &status)
{
    const bool dab = status.band == TunerBand::Dab;
    JsonBuilder body;
    body.addBool(keys::kBooted, JsonBool{status.booted});
    body.addText(keys::kBand, dab ? tokens::kBandDab : tokens::kBandFm);
    body.addBool(keys::kLocked, JsonBool{status.locked});
    body.addUnsigned(keys::kVolume, status.volume);
    addParts(body, status);
    return body.str();
}

}  // namespace api
