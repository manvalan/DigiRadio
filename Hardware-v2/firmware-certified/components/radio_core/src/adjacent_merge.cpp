// uses-cert: stamp-file GOLD 765D-BF81-8D96-E39C
/// @file
/// The merge of neighbouring channels.

#include "radio/adjacent_merge.hpp"

namespace radio {

namespace {

/// Whether above is the station of below heard one channel away.
// uses-cert: stamp GOLD 3EF4-EF9C-8C70-0BF4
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

// uses-cert: stamp GOLD 2A98-1342-C129-84F9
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

// uses-cert: stamp GOLD 9CA9-0A56-3AC2-9BCD
void AdjacentMerge::flush(IScanSink& sink)
{
    if (held_) {
        sink.add(*held_);
        held_.reset();
    }
}

// uses-cert: stamp GOLD F8A0-D60D-50A5-E0B8
std::size_t AdjacentMerge::count() const noexcept
{
    return count_;
}

}  // namespace radio
