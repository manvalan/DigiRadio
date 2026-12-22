// uses-cert: stamp-file GOLD A97B-8B25-E554-873C
/// @file
/// What a scan finds.
#pragma once

#include <cstdint>
#include <optional>

#include "core/id.hpp"
#include "core/quantity.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_ids.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/station_text.hpp"

namespace radio {

/// Tag of the RDS programme identification.
// uses-cert: stamp GOLD B364-FCE5-0138-5B0F
struct RdsProgramTag {
    using Rep = std::uint16_t;
};

/// Programme identification (PI) of an FM station.
using RdsProgramId = core::Id<RdsProgramTag>;

/// Strength of a received signal.
// uses-cert: stamp GOLD 42D7-A084-F123-B74B
struct SignalStrength {
    /// In dBuV.
    std::int8_t dbuv{0};
};

/// One FM station of the list.
// uses-cert: stamp GOLD BE48-9F23-787F-6843
struct FoundFm {
    /// Its channel.
    FmFrequency frequency;
    /// Its PI, when the RDS gave it.
    std::optional<RdsProgramId> programId{};
    /// Its name, empty when unknown.
    StationText name{};
    /// Signal strength.
    SignalStrength rssi{};
    /// Signal to noise ratio.
    core::Level<core::dB> snr{0};
};

/// One DAB audio service of the list.
// uses-cert: stamp GOLD 5F7F-E9C7-8A90-F852
struct FoundDab {
    /// Its channel.
    DabChannel channel;
    /// Its service.
    DabServiceId serviceId{0};
    /// Its audio component.
    DabComponentId componentId{0};
    /// Its label, empty when unknown.
    StationText name{};
    /// Its ensemble.
    DabEnsembleId ensemble{0};
};

/// Identity of a DAB ensemble.
// uses-cert: stamp GOLD E403-1A75-DD7E-7109
struct DabEnsembleInfo {
    /// EId.
    DabEnsembleId id{0};
    /// Label, empty when unknown.
    StationText label{};
};

/// The measures only a DAB point has.
// uses-cert: stamp GOLD FD27-7887-8308-9C09
struct DabPointLevels {
    /// Carrier to noise ratio.
    core::Level<core::dB> cnr{0};
    /// Quality of the fast information channel.
    core::Ratio<core::percent> ficQuality{0};
};

/// One measured point of a spectrum.
// uses-cert: stamp GOLD 4A9E-0208-0350-F442
struct SpectrumPoint {
    /// Its frequency.
    core::Frequency<core::kHz> frequency{0};
    /// Its DAB channel; absent on FM.
    std::optional<DabChannel> channel{};
    /// Signal strength.
    SignalStrength rssi{};
    /// Signal to noise ratio.
    core::Level<core::dB> snr{0};
    /// The DAB measures; absent on FM.
    std::optional<DabPointLevels> dab{};
};

}  // namespace radio
