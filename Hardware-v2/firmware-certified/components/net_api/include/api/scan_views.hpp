// uses-cert: stamp-file GOLD F1CC-4487-E262-0CB1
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
// uses-cert: stamp GOLD 24A6-7012-E277-0D57
struct ScanStepsTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Steps a search may be asked for.
// uses-cert: stamp GOLD 2449-7AA9-2888-9D73
struct ScanStepsRange {
    /// Fewest.
    static constexpr core::Id<ScanStepsTag> kMin{kMinScanSteps};
    /// Most.
    static constexpr core::Id<ScanStepsTag> kMax{kMaxScanSteps};
};

/// Step limit of a station search.
using ScanSteps = core::Bounded<core::Id<ScanStepsTag>, ScanStepsRange>;

/// The name a station search looks for, in lower case; empty looks for any.
// uses-cert: stamp GOLD F433-45C6-A5BB-20AB
class ScanName {
public:
    /// The filter that looks for any station.
    ScanName() = default;

    /// The filter of the text, its ASCII capitals made small. OutOfRange
    /// over kMaxScanNameBytes or with a control character.
    [[nodiscard]] static std::expected<ScanName, ApiError> make(
        std::string text);

    /// The text looked for.
    // uses-cert: stamp GOLD E43A-4E9D-989F-DFEF
    [[nodiscard]] const std::string& value() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD E64E-D9DC-BD62-CC74
    explicit ScanName(std::string text) noexcept : text_(std::move(text)) {}

    std::string text_;
};

/// Body of a station search.
// uses-cert: stamp GOLD 12AF-46CD-3C6D-EE27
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
// uses-cert: stamp GOLD 3F95-97F9-46B7-4B09
struct ScanStepCountTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};
/// Family of the index of a Band III ensemble.
// uses-cert: stamp GOLD 7066-9241-DF15-8A24
struct DabChannelNumberTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};
/// Family of the identifier of a DAB service.
// uses-cert: stamp GOLD 42C1-84DD-47B3-3CAC
struct DabServiceNumberTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};
/// Family of the identifier of a DAB component.
// uses-cert: stamp GOLD 0EA9-82FC-253B-10BF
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
// uses-cert: stamp GOLD FAE6-B6FA-657B-847C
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
// uses-cert: stamp GOLD 63B0-B68C-61BE-6AFB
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
// uses-cert: stamp GOLD F537-0DC1-9496-9655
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

/// One DAB service of a band scan.
// uses-cert: stamp GOLD 44CE-6700-4441-880C
struct DabStationHit {
    /// Centre frequency of the ensemble.
    core::Frequency<core::kHz> frequency{0};
    /// Name of the Band III channel, such as "5A".
    std::string channel{};
    /// The service.
    DabAddress address;
    /// Label of the service; an empty one is not sent.
    std::string stationName{};
};

/// Whether a band scan reached the end of the band.
enum class ScanCompleteness : std::uint8_t { Complete, Incomplete };

/// What a band scan found; the port fills the list of the band asked.
// uses-cert: stamp GOLD 3D13-3760-E0B3-2BF0
struct BandScanView {
    /// FM stations.
    std::vector<FmStationHit> fm{};
    /// DAB services.
    std::vector<DabStationHit> dab{};
    /// Incomplete when the deadline or a capacity cut the scan.
    ScanCompleteness completeness = ScanCompleteness::Complete;
};

}  // namespace api
