// uses-cert: stamp-file GOLD D51E-302F-1BA1-2514
/// @file
/// A scan source that publishes a given report, and the report of the
/// "scan" object at its longest: the declared worst case of its part.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

#include "radio/scan_ports.hpp"

namespace radio_health_test {

/// A source that publishes the report it is given and no results.
// uses-cert: stamp GOLD A015-F829-4C16-0C8E
class FixedScanSource final : public radio::IScanSource {
public:
    /// The report.
    radio::ScanReport value{};

    /// See the interface.
    // uses-cert: stamp GOLD 14D1-3A57-0DEF-2F62
    [[nodiscard]] radio::ScanReport report() const override
    {
        return value;
    }

    /// None.
    // uses-cert: stamp GOLD DBB8-7955-522C-71CC
    [[nodiscard]] std::size_t copyFm(
        std::size_t, std::span<std::optional<radio::FoundFm>>) const override
    {
        return 0;
    }

    /// None.
    // uses-cert: stamp GOLD 80C3-E2DC-CD23-B77D
    [[nodiscard]] std::size_t copyDab(
        std::size_t,
        std::span<std::optional<radio::FoundDab>>) const override
    {
        return 0;
    }

    /// None.
    // uses-cert: stamp GOLD 6F07-B85F-7167-4478
    [[nodiscard]] std::size_t copyPoints(
        std::size_t,
        std::span<std::optional<radio::SpectrumPoint>>) const override
    {
        return 0;
    }
};

/// The longest report with the given error: the longest names, numbers of
/// the most digits and a fault.
// uses-cert: stamp GOLD 94AC-1A7C-BB1A-593C
inline radio::ScanReport longestScan(radio::RadioError error)
{
    using Ms = std::numeric_limits<core::Delay<core::ms>::Rep>;
    using Khz = std::numeric_limits<core::Frequency<core::kHz>::Rep>;
    radio::ScanReport report{};
    report.state = radio::ScanState::Running;
    report.kind = radio::ScanKind::Spectrum;
    report.completeness = radio::ScanCompleteness::Incomplete;
    report.duration = core::Delay<core::ms>{Ms::min()};
    report.tally.fault = radio::ScanFault{
        core::Frequency<core::kHz>{Khz::min()},
        std::numeric_limits<std::uint8_t>::max(), error};
    return report;
}

}  // namespace radio_health_test
