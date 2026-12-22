// uses-cert: stamp-file GOLD 7CC6-1E44-B6FC-D88A
/// @file
/// The merge of neighbouring channels.

#include "radio/adjacent_merge.hpp"

namespace radio {

namespace {

/// Whether above is the station of below heard one channel away.
// uses-cert: stamp GOLD FAD4-D68D-FE18-E9CB
bool isSame(const FoundFm& below, const FoundFm& above) noexcept
{
    const bool close = above.frequency.frequency() -
                           below.frequency.frequency() <=
                       kSameStationSpan;
    const bool otherPi = below.programId && above.programId &&
                         below.programId != above.programId;
    return close && !otherPi;
}

}  // namespace

// uses-cert: stamp GOLD 9922-065D-675A-3B65
void AdjacentMerge::take(const FoundFm& station, IScanSink& sink)
{
    if (held_ && isSame(*held_, station)) {
        if (station.snr > held_->snr) {
            held_ = station;
        }
        return;
    }
    flush(sink);
    held_ = station;
    ++count_;
}

// uses-cert: stamp GOLD 6E9F-6BD6-A0AB-90BA
void AdjacentMerge::flush(IScanSink& sink)
{
    if (held_) {
        sink.add(*held_);
        held_.reset();
    }
}

// uses-cert: stamp GOLD 9E35-5971-6B0A-673B
std::size_t AdjacentMerge::count() const noexcept
{
    return count_;
}

}  // namespace radio
