// uses-cert: stamp-file GOLD C390-0167-9CB0-BA1F
/// @file
/// The members and words of the bodies of the antenna curve.
#pragma once

#include <array>
#include <string_view>

namespace api::keys {

/// Member of the request: the channels to measure.
inline constexpr std::string_view kChannels = "channels";
/// Members of a point and of a best.
inline constexpr std::string_view kRssi = "rssi";
/// Members of the answer besides state, progress, points and error.
inline constexpr std::string_view kProposal = "proposal";
inline constexpr std::string_view kInUse = "in_use";
inline constexpr std::string_view kBest = "best";
/// Member of the proposal: "line" or "offset".
inline constexpr std::string_view kProposalKind = "kind";
/// Members of a line.
inline constexpr std::string_view kVarm = "varm";
inline constexpr std::string_view kVarb = "varb";

}  // namespace api::keys

namespace api::tokens {

/// The words of the states, in the order of CurveJobState.
inline constexpr auto kCurveStateWords = std::to_array<std::string_view>(
    {"idle", "running", "done", "failed", "cancelled"});

/// The words of the errors, in the order of CurveError.
inline constexpr auto kCurveErrorWords = std::to_array<std::string_view>(
    {"too_few_channels", "narrow_span", "flat_curve", "out_of_limits",
     "cancelled", "radio", "incomplete"});

/// The words of the kinds of a proposal, in the order of CurveKindView.
inline constexpr auto kCurveKindWords =
    std::to_array<std::string_view>({"line", "offset"});

/// The words of the origins, in the order of VaractorOriginView.
inline constexpr auto kVaractorOriginWords =
    std::to_array<std::string_view>({"nvs", "factory"});

/// Value of "status" of a cancel asked.
inline constexpr std::string_view kCancelled = "cancelled";
/// Reason of a channel the plan does not have.
inline constexpr std::string_view kUnknownChannel = "unknown_channel";

}  // namespace api::tokens
