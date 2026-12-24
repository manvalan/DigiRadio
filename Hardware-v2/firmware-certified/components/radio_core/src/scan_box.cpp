// uses-cert: stamp-file GOLD AA9B-262B-BC62-E53C
/// @file
/// The published scan data.

#include "radio/scan_box.hpp"

#include <algorithm>

namespace radio {

namespace {

/// Marks the report when an item was dropped.
// uses-cert: stamp GOLD 504E-3DD1-CB41-5AE9
void note(ScanReport& report, ScanCompleteness added) noexcept
{
    report.completeness = std::max(report.completeness, added);
}

}  // namespace

// uses-cert: stamp GOLD 7FCB-AAB5-5FD0-5803
ScanBox::ScanBox(const core::IMonotonicClock& clock) noexcept : clock_(clock)
{
}

// uses-cert: stamp GOLD DD8A-F665-1B01-2DC9
void ScanBox::begin(const ScanRequest& request)
{
    const std::lock_guard lock(mutex_);
    lists_ = ScanLists{};
    started_ = clock_.now();
    report_ = ScanReport{.state = ScanState::Running,
                         .kind = request.kind,
                         .band = request.band};
}

// uses-cert: stamp GOLD 9E41-CA8C-7B0B-BBE6
void ScanBox::progress(core::Ratio<core::percent> done)
{
    const std::lock_guard lock(mutex_);
    report_.progress = std::max(report_.progress, done);
}

// uses-cert: stamp GOLD 5C77-5BF6-984F-D917
void ScanBox::add(const FoundFm& station)
{
    const std::lock_guard lock(mutex_);
    note(report_, lists_.fm.append(station));
}

// uses-cert: stamp GOLD EEBC-9A10-43CF-A2FA
void ScanBox::add(const FoundDab& service)
{
    const std::lock_guard lock(mutex_);
    note(report_, lists_.dab.append(service));
}

// uses-cert: stamp GOLD 8FF6-9937-CC98-CB1C
void ScanBox::add(const SpectrumPoint& point)
{
    const std::lock_guard lock(mutex_);
    note(report_, lists_.points.append(point));
}

// uses-cert: stamp GOLD 6B6F-2AF8-D9B1-BDC5
void ScanBox::rename(std::size_t place, const StationText& name)
{
    const std::lock_guard lock(mutex_);
    if (place >= lists_.fm.size()) {
        return;
    }
    FoundFm station = lists_.fm.at(place);
    station.name = name;
    lists_.fm.replace(place, station);
}

// uses-cert: stamp GOLD ECFC-891D-EE8D-149D
void ScanBox::finish(const ScanOutcome& outcome)
{
    const std::lock_guard lock(mutex_);
    report_.state = outcome.state;
    note(report_, outcome.completeness);
    report_.tally = outcome.tally;
    report_.duration = clock_.now() - started_;
}

// uses-cert: stamp GOLD C529-AA0D-A6AD-6B35
ScanReport ScanBox::report() const
{
    const std::lock_guard lock(mutex_);
    ScanReport copy = report_;
    if (copy.state == ScanState::Running) {
        copy.duration = clock_.now() - started_;
    }
    return copy;
}

// uses-cert: stamp GOLD 2B4E-4DF9-9B8C-0233
std::size_t ScanBox::copyFm(std::size_t from,
                            std::span<std::optional<FoundFm>> out) const
{
    const std::lock_guard lock(mutex_);
    return lists_.fm.copy(from, out);
}

// uses-cert: stamp GOLD D2C8-C27D-F8C4-ACAD
std::size_t ScanBox::copyDab(std::size_t from,
                             std::span<std::optional<FoundDab>> out) const
{
    const std::lock_guard lock(mutex_);
    return lists_.dab.copy(from, out);
}

// uses-cert: stamp GOLD 143A-B88C-35F8-D5EA
std::size_t ScanBox::copyPoints(
    std::size_t from, std::span<std::optional<SpectrumPoint>> out) const
{
    const std::lock_guard lock(mutex_);
    return lists_.points.copy(from, out);
}

}  // namespace radio
