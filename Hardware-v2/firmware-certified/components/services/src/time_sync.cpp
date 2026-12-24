// uses-cert: stamp-file GOLD 4CCC-1AC9-93C7-BBCF
/// @file
/// One round from the sources of the time to the sink.

#include "svc/time_sync.hpp"

namespace svc {

// uses-cert: stamp GOLD E5E9-B422-D054-E810
TimeSync::TimeSync(std::span<const ITimeSource* const> sources,
                   ITimeSink& sink)
    : sources_(sources), sink_(sink)
{
}

// uses-cert: stamp GOLD E352-DAFD-45EE-C760
void TimeSync::step()
{
    for (const ITimeSource* source : sources_) {
        if (const auto sample = source->latest()) {
            // A refusal is expected: the same or a worse sample again.
            static_cast<void>(sink_.offer(*sample));
        }
    }
}

}  // namespace svc
