// uses-cert: stamp-file GOLD 1F8F-3F67-3735-06B3
/// @file
/// Where the jobs write their results and where the readers take them.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "core/quantity.hpp"
#include "radio/scan_results.hpp"
#include "radio/scan_types.hpp"

namespace radio {

/// A fixed view of the last operation.
// uses-cert: stamp GOLD 85B2-DA23-D6ED-AC05
struct ScanReport {
    /// Where it stands.
    ScanState state{ScanState::Idle};
    /// What it is.
    ScanKind kind{ScanKind::Full};
    /// Its band.
    Band band{Band::Fm};
    /// Share done; it never goes down.
    core::Ratio<core::percent> progress{0};
    /// Whether the results are all.
    ScanCompleteness completeness{ScanCompleteness::Complete};
    /// How long it has taken.
    core::Delay<core::ms> duration{0};
    /// How far it went.
    ScanTally tally{};
};

/// Writing side of the scan data; only the radio task uses it.
// uses-cert: stamp GOLD 1785-2BFA-C7DF-B19C
class IScanSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IScanSink() = default;

    /// Forgets the last results: an operation starts.
    virtual void begin(const ScanRequest& request) = 0;

    /// Share done so far.
    virtual void progress(core::Ratio<core::percent> done) = 0;

    /// Adds an FM station; dropped, and marked, when the list is full.
    virtual void add(const FoundFm& station) = 0;

    /// Adds a DAB service; dropped, and marked, when the list is full.
    virtual void add(const FoundDab& service) = 0;

    /// Adds a spectrum point; dropped, and marked, when the list is full.
    virtual void add(const SpectrumPoint& point) = 0;

    /// Gives the name of the FM station at a place of the list.
    virtual void rename(std::size_t place, const StationText& name) = 0;

    /// The operation ended.
    virtual void finish(const ScanOutcome& outcome) = 0;
};

/// Reading side of the scan data; any task may use it.
// uses-cert: stamp GOLD 0B74-5B50-0576-C1BC
class IScanSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IScanSource() = default;

    /// State of the last operation.
    [[nodiscard]] virtual ScanReport report() const = 0;

    /// Copies FM stations from a place on; returns how many.
    [[nodiscard]] virtual std::size_t copyFm(
        std::size_t from,
        std::span<std::optional<FoundFm>> out) const = 0;

    /// Copies DAB services from a place on; returns how many.
    [[nodiscard]] virtual std::size_t copyDab(
        std::size_t from,
        std::span<std::optional<FoundDab>> out) const = 0;

    /// Copies spectrum points from a place on; returns how many.
    [[nodiscard]] virtual std::size_t copyPoints(
        std::size_t from,
        std::span<std::optional<SpectrumPoint>> out) const = 0;
};

}  // namespace radio
