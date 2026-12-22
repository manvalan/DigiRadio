// uses-cert: stamp-file GOLD 0A33-84C2-CAF1-550D
/// @file
/// The tuner as the HTTP layer sees it. The owners of the domain map their
/// state into these values when the application is composed.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "api/ui_text.hpp"
#include "core/quantity.hpp"
#include "radio/af_list.hpp"
#include "radio/fm_time.hpp"
#include "radio/rds_values.hpp"

namespace api {

/// Band of the tuner.
enum class TunerBand { Fm, Dab };

/// Title and artist of what is on air; an empty text is not sent.
// uses-cert: stamp GOLD 6E66-868A-3EB1-6220
struct ItemTagsView {
    /// Title of the item.
    UiText title;
    /// Artist of the item.
    UiText artist;
};

/// What the tuner measures on the FM frequency.
// uses-cert: stamp GOLD B9DE-B468-7AA0-9DB4
struct FmSignalView {
    /// Tuned frequency in kHz. The app requires it.
    std::uint32_t frequencyKhz = 0;
    /// Signal strength in dBuV.
    std::optional<std::int32_t> rssiDbuv;
    /// Signal to noise ratio in dB.
    std::optional<std::int32_t> snrDb;
    /// Carrier offset, already scaled from the chip units.
    std::optional<core::Deviation<core::ppm>> freqOff;
    /// Stereo pilot detected.
    std::optional<bool> stereo;
};

/// What the RDS of the FM station says. Empty values are not sent.
// uses-cert: stamp GOLD A546-E87C-A9BF-E8D0
struct FmRdsView {
    /// Programme service name.
    std::string stationName;
    /// RadioText.
    std::string radiotext;
    /// Title and artist from the RT+ tags.
    ItemTagsView rtPlus;
    /// Programme identification code.
    std::optional<radio::RdsProgramId> programId;
    /// Alternate frequencies.
    radio::AfList alternates{};
    /// Programme type (PTY).
    std::optional<radio::ProgrammeType> programmeType{};
    /// The last clock time the station sent, in UTC: up to a minute old.
    std::optional<radio::UtcTime> clockUtc{};
};

/// The FM part of the status.
// uses-cert: stamp GOLD 2575-5DA5-BE9C-D830
struct FmPartView {
    /// Measures of the radio signal.
    FmSignalView signal;
    /// Content of the RDS.
    FmRdsView rds;
};

/// What the tuner measures on the DAB ensemble.
// uses-cert: stamp GOLD 38C7-542B-D9E2-81F6
struct DabSignalView {
    /// Band III ensemble index.
    std::uint8_t freqIndex = 0;
    /// Quality of the fast information channel, 0 to 100.
    std::optional<std::uint8_t> ficQuality;
    /// Carrier to noise ratio in dB.
    std::optional<std::int32_t> cnrDb;
    /// Signal strength in dBuV.
    std::optional<std::int32_t> rssiDbuv;
};

/// The DAB service being played. Empty values are not sent.
// uses-cert: stamp GOLD E416-92D5-DB37-5CD1
struct DabProgrammeView {
    /// Identifier of the service.
    std::optional<std::uint32_t> serviceId;
    /// Audio component of the service.
    std::optional<std::uint32_t> componentId;
    /// Dynamic label.
    UiText dynamicLabel;
    /// Title and artist from the DL+ tags.
    ItemTagsView dlPlus;
    /// Number of the current slideshow image.
    std::optional<std::uint32_t> slideId;
};

/// The DAB part of the status.
// uses-cert: stamp GOLD A47E-7B02-2C19-F150
struct DabPartView {
    /// Measures of the radio signal.
    DabSignalView signal;
    /// The programme on air.
    DabProgrammeView programme;
};

/// Snapshot of the tuner. Only the part of its band is sent.
// uses-cert: stamp GOLD 66FE-3142-BBDD-838D
struct TunerStatusView {
    /// The tuner chip has started.
    bool booted = false;
    /// Active band.
    TunerBand band = TunerBand::Fm;
    /// A valid signal is received.
    bool locked = false;
    /// Level of the Si4684 attenuator, 0 to 63, as the legacy firmware.
    std::uint8_t volume = 0;
    /// FM values, absent while nothing is known.
    std::optional<FmPartView> fm;
    /// DAB values, absent while nothing is known.
    std::optional<DabPartView> dab;
};

/// One programme of the DAB ensemble.
// uses-cert: stamp GOLD F970-5AF1-9B9D-1ABA
struct DabServiceView {
    /// Identifier of the service.
    std::uint32_t serviceId = 0;
    /// Audio component of the service.
    std::uint32_t componentId = 0;
    /// Programme label in UTF-8; what follows a NUL is not sent.
    std::string label;
};

/// Body of a tune request; only the field of its band is meaningful.
// uses-cert: stamp GOLD 0D82-6909-F5C2-D6C8
struct TuneRequest {
    /// Band to tune.
    TunerBand band = TunerBand::Fm;
    /// FM frequency in kHz.
    std::uint32_t frequencyKhz = 0;
    /// DAB ensemble index.
    std::uint8_t freqIndex = 0;
    /// Antenna capacitor override; absent lets the chip choose.
    std::optional<std::uint8_t> antCap{};
};

/// Body of a play request.
// uses-cert: stamp GOLD 8372-2DA5-13FA-8BAA
struct PlayRequest {
    /// DAB service to play.
    std::uint32_t serviceId = 0;
    /// Audio component of the service.
    std::uint32_t componentId = 0;
};

/// Way of an FM seek.
enum class SeekDirection { Up, Down };

}  // namespace api
