// uses-cert: stamp-file GOLD 0DA2-5859-EDCE-E994
/// @file
/// The tuner as the HTTP layer sees it. The owners of the domain map their
/// state into these values when the application is composed.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "api/antenna_choice.hpp"
#include "api/ui_text.hpp"
#include "core/quantity.hpp"
#include "radio/af_list.hpp"
#include "radio/fm_time.hpp"
#include "radio/rds_values.hpp"

namespace api {

/// Band of the tuner.
enum class TunerBand { Fm, Dab };

/// Title and artist of what is on air; an empty text is not sent.
// uses-cert: stamp GOLD 94E5-240B-5347-8506
struct ItemTagsView {
    /// Title of the item.
    UiText title;
    /// Artist of the item.
    UiText artist;
};

/// What the tuner measures on the FM frequency.
// uses-cert: stamp GOLD 56BF-53AD-4D0C-DD1B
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
// uses-cert: stamp GOLD 91C8-2180-B9F7-4364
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
// uses-cert: stamp GOLD CA4A-143E-075F-4D1E
struct FmPartView {
    /// Measures of the radio signal.
    FmSignalView signal;
    /// Content of the RDS.
    FmRdsView rds;
};

/// What the tuner measures on the DAB ensemble.
// uses-cert: stamp GOLD AA49-4531-DF8E-523E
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
// uses-cert: stamp GOLD 80B9-79BD-73D4-E370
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
// uses-cert: stamp GOLD 68C7-386D-9F9C-CBA7
struct DabPartView {
    /// Measures of the radio signal.
    DabSignalView signal;
    /// The programme on air.
    DabProgrammeView programme;
};

/// Snapshot of the tuner. Only the part of its band is sent.
// uses-cert: stamp GOLD 7691-EBF3-D5F1-5631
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
    /// A seek or a scan holds the radio: band and channel are those it is
    /// looking at. For the resume of the analog side; the status route
    /// does not send it.
    bool scanning = false;
};

/// One programme of the DAB ensemble.
// uses-cert: stamp GOLD 120F-8F26-BB9A-7440
struct DabServiceView {
    /// Identifier of the service.
    std::uint32_t serviceId = 0;
    /// Audio component of the service.
    std::uint32_t componentId = 0;
    /// Programme label in UTF-8; what follows a NUL is not sent.
    std::string label;
};

/// Body of a tune request; only the field of its band is meaningful.
// uses-cert: stamp GOLD 39A8-106F-57A9-17CA
struct TuneRequest {
    /// Band to tune.
    TunerBand band = TunerBand::Fm;
    /// FM frequency in kHz.
    std::uint32_t frequencyKhz = 0;
    /// DAB ensemble index.
    std::uint8_t freqIndex = 0;
    /// Where the antenna capacitor comes from.
    AntennaChoice antenna = AntennaChoice::automatic();
};

/// Body of a play request.
// uses-cert: stamp GOLD 980D-2F4F-E023-F408
struct PlayRequest {
    /// DAB service to play.
    std::uint32_t serviceId = 0;
    /// Audio component of the service.
    std::uint32_t componentId = 0;
};

/// Way of an FM seek.
enum class SeekDirection { Up, Down };

}  // namespace api
