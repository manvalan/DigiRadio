// uses-cert: stamp-file GOLD C69E-24A9-E3EA-1BED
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
// uses-cert: stamp GOLD E8A6-766E-D2A2-4B04
struct FmHop {
    FmFrequency from;
    FmFrequency to;

    [[nodiscard]] bool operator==(const FmHop&) const noexcept = default;
};

namespace follow {

/// A search on FM started.
// uses-cert: stamp GOLD 8C85-7D98-6749-A6FF
struct FmHunted {};
/// An FM search changed frequency.
// uses-cert: stamp GOLD C4FD-C8C6-FC62-78C6
struct FmSwitched {
    FmHop hop;
};
/// A search from DAB started.
// uses-cert: stamp GOLD A7F0-4565-36FB-1854
struct DabHunted {};
/// A DAB service was found on another ensemble.
// uses-cert: stamp GOLD 7E8F-C971-1F65-B0C9
struct DabSwitched {};
/// The programme is now heard on FM in place of DAB.
// uses-cert: stamp GOLD 89F1-7DCA-9ACD-6A77
struct FellBack {};
/// The radio is back on DAB.
// uses-cert: stamp GOLD CA1D-2FAC-432A-8F84
struct Returned {};
/// The user took the radio: no fallback any more.
// uses-cert: stamp GOLD EB05-F56F-29BF-0725
struct FallbackEnded {};

}  // namespace follow

/// One thing worth counting.
using FollowEvent =
    std::variant<follow::FmHunted, follow::FmSwitched, follow::DabHunted,
                 follow::DabSwitched, follow::FellBack, follow::Returned,
                 follow::FallbackEnded>;

/// Where the events of following go.
// uses-cert: stamp GOLD 4818-D5C2-619C-8F77
class IFollowLog {
public:
    virtual ~IFollowLog() = default;

    /// Counts the event.
    virtual void note(const FollowEvent& event) = 0;
};

}  // namespace radio
