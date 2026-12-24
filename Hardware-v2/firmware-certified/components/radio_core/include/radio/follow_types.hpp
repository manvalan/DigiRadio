// uses-cert: stamp-file GOLD 7CE4-6B9B-8BC8-9546
/// @file
/// States and events of service following.
#pragma once

#include <cstdint>
#include <optional>
#include <variant>

#include "core/point.hpp"
#include "radio/fm_frequency.hpp"

namespace radio {

/// Whether it is time to search.
enum class HuntNeed : std::uint8_t { None, Hunt };

/// Where a search stands.
enum class HuntState : std::uint8_t { Searching, Switched, Restored };

/// What the gate of a search is told about a measure.
enum class SignalCondition : std::uint8_t { Fine, Weak };

/// The last automatic change of FM frequency.
// uses-cert: stamp GOLD EF40-D24B-2874-10BF
struct FmHop {
    FmFrequency from;
    FmFrequency to;

    [[nodiscard]] bool operator==(const FmHop&) const noexcept = default;
};

namespace follow {

/// A search on FM started.
// uses-cert: stamp GOLD BB3F-AE8E-2EC0-6E73
struct FmHunted {};
/// An FM search changed frequency.
// uses-cert: stamp GOLD A45C-8F66-4CEE-BE59
struct FmSwitched {
    FmHop hop;
};
/// A search from DAB started.
// uses-cert: stamp GOLD A31E-B1F9-DE41-EC3B
struct DabHunted {};
/// A DAB service was found on another ensemble.
// uses-cert: stamp GOLD 17DA-7BF8-3736-907A
struct DabSwitched {};
/// The programme is now heard on FM in place of DAB.
// uses-cert: stamp GOLD 0510-55E3-E8DF-0F3C
struct FellBack {};
/// The radio is back on DAB.
// uses-cert: stamp GOLD 14A3-475D-DB4F-75A8
struct Returned {};
/// The user took the radio: no fallback any more.
// uses-cert: stamp GOLD 4A8C-E407-2871-0BD8
struct FallbackEnded {};

}  // namespace follow

/// One thing worth counting.
using FollowEvent =
    std::variant<follow::FmHunted, follow::FmSwitched, follow::DabHunted,
                 follow::DabSwitched, follow::FellBack, follow::Returned,
                 follow::FallbackEnded>;

/// Where the events of following go.
// uses-cert: stamp GOLD D015-A8A8-FF10-975F
class IFollowLog {
public:
    virtual ~IFollowLog() = default;

    /// Counts the event.
    virtual void note(const FollowEvent& event) = 0;
};

}  // namespace radio
