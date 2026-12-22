// uses-cert: stamp-file GOLD AE49-6638-C3E9-C158
/// @file
/// What the scan ports take and answer. The owners of the domain map their
/// state into these values.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "api/tuner_views.hpp"
#include "core/bounded.hpp"
#include "core/id.hpp"
#include "core/quantity.hpp"

namespace api {

/// The accepted counts of a search: max_steps of the legacy.
// uses-cert: stamp GOLD 2DFF-4FC8-ECA4-955A
struct SearchStepsRange {
    static constexpr std::uint8_t kMin = 1;
    static constexpr std::uint8_t kMax = 255;
};

/// Most entries or channels a search examines.
using SearchSteps = core::Bounded<std::uint8_t, SearchStepsRange>;

/// Tag of a DAB index of the frequency list.
// uses-cert: stamp GOLD E90E-F2A0-634B-054C
struct FreqIndexTag {
    using Rep = std::uint8_t;
};

/// Tag of a DAB service identifier.
// uses-cert: stamp GOLD 7A7A-C858-BE22-89BB
struct FoundServiceTag {
    using Rep = std::uint32_t;
};

/// Tag of a DAB component identifier.
// uses-cert: stamp GOLD BDFB-A925-9F1C-5E06
struct FoundComponentTag {
    using Rep = std::uint32_t;
};

/// A search for a station by name; an empty name takes the first one.
// uses-cert: stamp GOLD 15C8-EE9B-F32C-3B4E
struct StationSearch {
    /// Band to search.
    TunerBand band = TunerBand::Fm;
    /// Name to hold, ignoring case.
    std::string name{};
    /// Limit of the search; absent takes the legacy default.
    std::optional<SearchSteps> maxSteps{};
};

/// Strength of a signal.
// uses-cert: stamp GOLD 01DF-646A-212F-D1AC
struct SignalDbuv {
    /// In dBuV.
    std::int8_t value = 0;
};

/// One FM station found.
// uses-cert: stamp GOLD D3CA-1C0A-3E91-2587
struct FmStationView {
    /// Its frequency.
    core::Frequency<core::kHz> frequency{0};
    /// Signal strength.
    SignalDbuv rssi{};
    /// Signal to noise ratio.
    core::Level<core::dB> snr{0};
    /// Its name; empty when unknown.
    std::string name{};
};

/// One DAB service found.
// uses-cert: stamp GOLD 7759-3CFC-C4F9-B8B7
struct DabStationView {
    /// Frequency of its channel.
    core::Frequency<core::kHz> frequency{0};
    /// Name of its channel, such as "5A".
    std::string channel{};
    /// Index of its channel.
    core::Id<FreqIndexTag> freqIndex{0};
    /// Its service.
    core::Id<FoundServiceTag> serviceId{0};
    /// Its audio component.
    core::Id<FoundComponentTag> componentId{0};
    /// Its label.
    std::string name{};
};

/// How a search by name ended: "found" or "not_found".
// uses-cert: stamp GOLD CBCB-16D2-F4AC-7738
struct SearchView {
    /// Band searched.
    TunerBand band = TunerBand::Fm;
    /// Stations or channels examined.
    std::size_t steps = 0;
    /// The FM station, when one was found.
    std::optional<FmStationView> fm{};
    /// The DAB service, when one was found.
    std::optional<DabStationView> dab{};
};

/// Whether a list has all there was: the "complete" member.
enum class ListCompleteness { Complete, Incomplete };

/// The stations of a whole band.
// uses-cert: stamp GOLD 9D12-9D1D-C3DD-8B75
struct BandListView {
    /// Whether nothing was left out.
    ListCompleteness completeness = ListCompleteness::Complete;
    /// FM stations; empty on DAB.
    std::vector<FmStationView> fm{};
    /// DAB services; empty on FM.
    std::vector<DabStationView> dab{};
};

/// The state member of the spectrum.
enum class SpectrumState { Idle, Running, Done, Failed };

/// The DAB measures of a point.
// uses-cert: stamp GOLD B835-6720-4835-238F
struct DabPointView {
    /// Name of the channel.
    std::string channel{};
    /// Carrier to noise ratio.
    core::Level<core::dB> cnr{0};
    /// Quality of the fast information channel.
    core::Ratio<core::percent> ficQuality{0};
};

/// One point of the spectrum.
// uses-cert: stamp GOLD 2709-2273-E3C2-DF91
struct SpectrumPointView {
    /// Its frequency.
    core::Frequency<core::kHz> frequency{0};
    /// Signal strength.
    SignalDbuv rssi{};
    /// Signal to noise ratio.
    core::Level<core::dB> snr{0};
    /// DAB measures; absent on FM.
    std::optional<DabPointView> dab{};
};

/// The spectrum as GET /api/tuner/spectrum answers it.
// uses-cert: stamp GOLD B1D5-613C-A018-C8E0
struct SpectrumView {
    /// Where the sweep stands.
    SpectrumState state = SpectrumState::Idle;
    /// Band of the points.
    TunerBand band = TunerBand::Fm;
    /// Share done.
    core::Ratio<core::percent> progress{0};
    /// The points measured so far.
    std::vector<SpectrumPointView> points{};
};

}  // namespace api
