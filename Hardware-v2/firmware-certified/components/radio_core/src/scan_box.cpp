// uses-cert: stamp-file GOLD DFD8-345E-9DC1-CF18
/// @file
/// The published scan data.

#include "radio/scan_box.hpp"

#include <algorithm>

namespace radio {

namespace {

/// Marks the report when an item was dropped.
// uses-cert: stamp GOLD 16E9-2F32-4F3A-40C0
void note(ScanReport& report, ScanCompleteness added) noexcept
{
    report.completeness = std::max(report.completeness, added);
}

}  // namespace

// uses-cert: stamp GOLD 4015-15D2-095C-C27D
ScanBox::ScanBox(const core::IMonotonicClock& clock) noexcept : clock_(clock)
{
}

// uses-cert: stamp GOLD 717E-0961-8358-3D1A
void ScanBox::begin(const ScanRequest& request)
{
    const std::lock_guard lock(mutex_);
    lists_ = ScanLists{};
    started_ = clock_.now();
    report_ = ScanReport{.state = ScanState::Running,
                         .kind = request.kind,
                         .band = request.band};
}

// uses-cert: stamp GOLD 8C97-5EC4-4D39-7913
void ScanBox::progress(core::Ratio<core::percent> done)
{
    const std::lock_guard lock(mutex_);
    report_.progress = std::max(report_.progress, done);
}

// uses-cert: stamp GOLD D41A-7A62-1E45-02D5
void ScanBox::add(const FoundFm& station)
{
    const std::lock_guard lock(mutex_);
    note(report_, lists_.fm.append(station));
}

// uses-cert: stamp GOLD 9112-3A18-C2D1-FE1F
void ScanBox::add(const FoundDab& service)
{
    const std::lock_guard lock(mutex_);
    note(report_, lists_.dab.append(service));
}

// uses-cert: stamp GOLD 5BD3-319F-6BFF-4555
void ScanBox::add(const SpectrumPoint& point)
{
    const std::lock_guard lock(mutex_);
    note(report_, lists_.points.append(point));
}

// uses-cert: stamp GOLD 07EB-8DA5-9EAB-5760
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

// uses-cert: stamp GOLD 135C-349A-800D-6082
void ScanBox::finish(const ScanOutcome& outcome)
{
    const std::lock_guard lock(mutex_);
    report_.state = outcome.state;
    note(report_, outcome.completeness);
    report_.tally = outcome.tally;
    report_.duration = clock_.now() - started_;
}

// uses-cert: stamp GOLD 7A13-5F25-EDCF-914C
ScanReport ScanBox::report() const
{
    const std::lock_guard lock(mutex_);
    ScanReport copy = report_;
    if (copy.state == ScanState::Running) {
        copy.duration = clock_.now() - started_;
    }
    return copy;
}

// uses-cert: stamp GOLD CF85-DC0D-3BC6-50D6
std::size_t ScanBox::copyFm(std::size_t from,
                            std::span<std::optional<FoundFm>> out) const
{
    const std::lock_guard lock(mutex_);
    return lists_.fm.copy(from, out);
}

// uses-cert: stamp GOLD 265B-AB87-6E30-8B37
std::size_t ScanBox::copyDab(std::size_t from,
                             std::span<std::optional<FoundDab>> out) const
{
    const std::lock_guard lock(mutex_);
    return lists_.dab.copy(from, out);
}

// uses-cert: stamp GOLD 4EC4-0C11-CD79-CD67
std::size_t ScanBox::copyPoints(
    std::size_t from, std::span<std::optional<SpectrumPoint>> out) const
{
    const std::lock_guard lock(mutex_);
    return lists_.points.copy(from, out);
}

}  // namespace radio
