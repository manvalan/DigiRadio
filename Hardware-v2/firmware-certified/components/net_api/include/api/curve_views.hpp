// uses-cert: stamp-file GOLD D7B9-F845-6A0C-C7A2
/// @file
/// The curve of the DAB antenna as the HTTP layer sees it.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/quantity.hpp"

namespace api {

/// Where the curve is.
enum class CurveJobState : std::uint8_t {
    Idle,
    Running,
    Done,
    Failed,
    Cancelled
};

/// Why a curve gives no proposal.
enum class CurveError : std::uint8_t {
    TooFewChannels,
    NarrowSpan,
    FlatCurve,
    OutOfLimits,
    Cancelled,
    Radio,
    /// The time ran out or a point was skipped: no proposal to apply.
    Incomplete
};

/// Where the line in use comes from.
enum class VaractorOriginView : std::uint8_t { Nvs, Factory };

/// VARM and VARB as the chip takes them (AN851 p. 17).
// uses-cert: stamp GOLD 733F-82BF-4DF1-D337
struct VaractorCodesView {
    /// VARM, thousandths of a step per MHz.
    std::int16_t varm;
    /// VARB, the step at 0 MHz.
    std::int16_t varb;
};

/// The line the chip takes from its next start, and its origin.
// uses-cert: stamp GOLD 6C79-CA33-46DA-3057
struct VaractorInUseView {
    /// The codes.
    VaractorCodesView codes;
    /// Saved in the NVS, or the factory constants.
    VaractorOriginView origin;
};

/// One point: a channel tuned with a forced capacitor.
// uses-cert: stamp GOLD 0AB8-4CF2-1A5B-D46A
struct CurvePointView {
    /// Name of the channel, such as "12A".
    std::string channel;
    /// The capacitor of the tune.
    std::uint8_t antcap;
    /// The mean level read, in dBuV.
    double rssi;
};

/// The best capacitor of one channel.
// uses-cert: stamp GOLD D896-DC30-C59C-8EC4
struct CurveBestView {
    /// Name of the channel.
    std::string channel;
    /// Its best capacitor.
    std::uint8_t antcap;
};

/// A line the curve proposes, and the bests it was made from.
// uses-cert: stamp GOLD FBD0-7563-F616-B59D
struct CurveProposalView {
    /// The codes.
    VaractorCodesView codes;
    /// The bests, one for each channel that rose above the noise.
    std::vector<CurveBestView> best;
};

/// The last curve of this boot and the line in use.
// uses-cert: stamp GOLD BB05-9EE7-571F-91C7
struct CurveJobView {
    /// Where it is.
    CurveJobState state = CurveJobState::Idle;
    /// Share done.
    core::Ratio<core::percent> progress{0};
    /// The points measured so far.
    std::vector<CurvePointView> points{};
    /// The proposal of a complete curve.
    std::optional<CurveProposalView> proposal{};
    /// Why an ended curve gives none.
    std::optional<CurveError> error{};
    /// The line in use.
    VaractorInUseView inUse{};
};

/// The channels asked; none asks for the default ones.
// uses-cert: stamp GOLD 65ED-D4BF-8FD3-9E99
struct CurveChannels {
    /// Their names.
    std::vector<std::string> names{};
};

}  // namespace api
