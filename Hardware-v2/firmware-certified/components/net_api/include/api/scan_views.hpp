// uses-cert: stamp-file GOLD 88DE-7B31-3015-CB50
/// @file
/// The station search and the band scan as the HTTP layer sees them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "api/api_error.hpp"
#include "api/scan_constants.hpp"
#include "api/tuner_views.hpp"
#include "core/bounded.hpp"
#include "core/id.hpp"
#include "core/quantity.hpp"

namespace api {

/// Family of the step limit of a station search.
// uses-cert: stamp GOLD F8C1-E738-9573-EA87
struct ScanStepsTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Steps a search may be asked for.
// uses-cert: stamp GOLD D461-7ADD-FD6D-E14E
struct ScanStepsRange {
    /// Fewest.
    static constexpr core::Id<ScanStepsTag> kMin{kMinScanSteps};
    /// Most.
    static constexpr core::Id<ScanStepsTag> kMax{kMaxScanSteps};
};

/// Step limit of a station search.
using ScanSteps = core::Bounded<core::Id<ScanStepsTag>, ScanStepsRange>;

/// The name a station search looks for, in lower case; empty looks for any.
// uses-cert: stamp GOLD 4FEF-4CB8-2C77-8630
class ScanName {
public:
    /// The filter that looks for any station.
    ScanName() = default;

    /// The filter of the text, its ASCII capitals made small. OutOfRange
    /// over kMaxScanNameBytes or with a control character.
    [[nodiscard]] static std::expected<ScanName, ApiError> make(
        std::string text);

    /// The text looked for.
    // uses-cert: stamp GOLD 2C1F-E436-6FAC-9461
    [[nodiscard]] const std::string& value() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 591D-F869-B74D-A49C
    explicit ScanName(std::string text) noexcept : text_(std::move(text)) {}

    std::string text_;
};

/// Body of a station search.
// uses-cert: stamp GOLD CA13-657C-8477-F067
struct ScanRequest {
    /// Band to search.
    TunerBand band = TunerBand::Fm;
    /// Most steps of the search.
    ScanSteps maxSteps =
        ScanSteps::fixed(core::Id<ScanStepsTag>{kDefaultFmScanSteps});
    /// Name looked for.
    ScanName name{};
};

/// Families of the numbers of a scan answer.
// uses-cert: stamp GOLD 879B-E824-22C1-2EE8
struct ScanStepCountTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};
/// Family of the index of a Band III ensemble.
// uses-cert: stamp GOLD 859D-7E8B-69EA-CA0A
struct DabChannelNumberTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};
/// Family of the identifier of a DAB service.
// uses-cert: stamp GOLD C42E-8512-3D03-3379
struct DabServiceNumberTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};
/// Family of the identifier of a DAB component.
// uses-cert: stamp GOLD 9B50-4D0D-3B5D-E052
struct DabComponentNumberTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};

/// Steps a search has taken.
using ScanStepCount = core::Id<ScanStepCountTag>;
/// Index of a Band III ensemble.
using DabChannelNumber = core::Id<DabChannelNumberTag>;
/// Identifier of a DAB service.
using DabServiceNumber = core::Id<DabServiceNumberTag>;
/// Identifier of a DAB component.
using DabComponentNumber = core::Id<DabComponentNumberTag>;

/// Where a DAB service is.
// uses-cert: stamp GOLD 6438-B47F-8E82-9CD4
struct DabAddress {
    /// Ensemble of the service.
    DabChannelNumber freqIndex{0};
    /// The service.
    DabServiceNumber service{0};
    /// Its audio component.
    DabComponentNumber component{0};
};

/// Whether a search met what it looked for.
enum class ScanMatch : std::uint8_t { Found, NotFound };

/// How a station search ended.
// uses-cert: stamp GOLD 2803-189F-C360-729B
struct ScanOutcome {
    /// Band searched.
    TunerBand band = TunerBand::Fm;
    /// Found or not.
    ScanMatch match = ScanMatch::NotFound;
    /// Steps taken.
    ScanStepCount steps{0};
    /// Frequency of the station found.
    std::optional<core::Frequency<core::kHz>> frequency{};
    /// DAB service found.
    std::optional<DabAddress> dab{};
    /// Name of the station found; an empty one is not sent.
    std::string stationName{};
};

/// One FM station of a band scan.
// uses-cert: stamp GOLD E89E-530E-9A20-9E9B
struct FmStationHit {
    /// Frequency of the station.
    core::Frequency<core::kHz> frequency{0};
    /// Signal strength.
    core::Level<core::dBuV> rssi{0};
    /// Signal to noise ratio.
    core::Level<core::dB> snr{0};
    /// RDS name; an empty one is not sent.
    std::string stationName{};
};

/// Whether a band scan reached the end of the band, or whether the
/// service list of an ensemble was whole.
enum class ScanCompleteness : std::uint8_t { Complete, Incomplete };

/// One DAB service of a band scan.
// uses-cert: stamp GOLD 3418-1FAB-666B-341B
struct DabStationHit {
    /// Centre frequency of the ensemble.
    core::Frequency<core::kHz> frequency{0};
    /// Name of the Band III channel, such as "5A".
    std::string channel{};
    /// The service.
    DabAddress address;
    /// Label of the service; an empty one is not sent.
    std::string stationName{};
    /// Incomplete when the list of the ensemble still changed at the end
    /// of its wait: the service list is partial.
    ScanCompleteness list = ScanCompleteness::Complete;
};

/// What a band scan found; the port fills the list of the band asked.
// uses-cert: stamp GOLD 12F6-4A07-74D4-1151
struct BandScanView {
    /// FM stations.
    std::vector<FmStationHit> fm{};
    /// DAB services.
    std::vector<DabStationHit> dab{};
    /// Incomplete when the deadline or a capacity cut the scan.
    ScanCompleteness completeness = ScanCompleteness::Complete;
};

}  // namespace api
