// uses-cert: stamp-file GOLD 7E74-3B5A-1FA5-CDF9
/// @file
/// What a scan finds.
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_ids.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/list_wait.hpp"
#include "radio/rds_values.hpp"
#include "radio/signal_types.hpp"
#include "radio/station_text.hpp"

namespace radio {

/// One FM station of the list.
// uses-cert: stamp GOLD 6062-E406-C0F7-7CF7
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
// uses-cert: stamp GOLD 28CA-D7A9-9A54-DFA2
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
    /// How the list of its ensemble ended: Settled, or TimedOut when it
    /// still changed at the end of the wait (a partial list).
    ListWait list = ListWait::Settled;
};

/// Identity of a DAB ensemble.
// uses-cert: stamp GOLD 403F-97E9-5395-68F4
struct DabEnsembleInfo {
    /// EId.
    DabEnsembleId id{0};
    /// Label, empty when unknown.
    StationText label{};
};

/// The measures only a DAB point has.
// uses-cert: stamp GOLD B660-318C-FED8-FF31
struct DabPointLevels {
    /// Carrier to noise ratio.
    core::Level<core::dB> cnr{0};
    /// Quality of the fast information channel.
    core::Ratio<core::percent> ficQuality{0};
};

/// One measured point of a spectrum.
// uses-cert: stamp GOLD B497-7A42-CFF1-64DA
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
