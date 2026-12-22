// uses-cert: stamp-file GOLD 1630-FD16-C3B6-ACD2
/// @file
/// The scan data shared between the radio task and the readers.
#pragma once

#include <mutex>

#include "core/monotonic_clock.hpp"
#include "radio/fixed_list.hpp"
#include "radio/scan_ports.hpp"

namespace radio {

/// The lists of one operation.
// uses-cert: stamp GOLD 4A7D-2459-16F2-C558
struct ScanLists {
    /// FM stations.
    FixedList<FoundFm, kScanFmCapacity> fm{};
    /// DAB services.
    FixedList<FoundDab, kScanDabCapacity> dab{};
    /// Spectrum points.
    FixedList<SpectrumPoint, kScanPointCapacity> points{};
};

/// Keeps the last scan. Every call takes the lock. About 40 KB: keep it
/// static, in PSRAM on the board.
// uses-cert: stamp GOLD AECA-0DD0-C1B3-CD0C
class ScanBox final : public IScanSink, public IScanSource {
public:
    /// The clock must outlive the box.
    explicit ScanBox(const core::IMonotonicClock& clock) noexcept;

    /// See IScanSink.
    void begin(const ScanRequest& request) override;
    /// See IScanSink.
    void progress(core::Ratio<core::percent> done) override;
    /// See IScanSink.
    void add(const FoundFm& station) override;
    /// See IScanSink.
    void add(const FoundDab& service) override;
    /// See IScanSink.
    void add(const SpectrumPoint& point) override;
    /// See IScanSink.
    void rename(std::size_t place, const StationText& name) override;
    /// See IScanSink.
    void finish(const ScanOutcome& outcome) override;

    /// See IScanSource.
    [[nodiscard]] ScanReport report() const override;
    /// See IScanSource.
    [[nodiscard]] std::size_t copyFm(
        std::size_t from,
        std::span<std::optional<FoundFm>> out) const override;
    /// See IScanSource.
    [[nodiscard]] std::size_t copyDab(
        std::size_t from,
        std::span<std::optional<FoundDab>> out) const override;
    /// See IScanSource.
    [[nodiscard]] std::size_t copyPoints(
        std::size_t from,
        std::span<std::optional<SpectrumPoint>> out) const override;

private:
    const core::IMonotonicClock& clock_;
    mutable std::mutex mutex_;
    core::Instant<core::ms> started_{core::Delay<core::ms>{0}};
    ScanReport report_{};
    ScanLists lists_{};
};

static_assert(sizeof(ScanBox) <= kScanMemoryLimit,
              "the scan data must fit its share of PSRAM");

}  // namespace radio
