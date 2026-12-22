// uses-cert: stamp-file GOLD 515E-AD4E-6153-579C
/// @file
/// One round from the sources of the time to the sink.

#include "svc/time_sync.hpp"

namespace svc {

// uses-cert: stamp GOLD 3900-2F64-A81E-B8DE
TimeSync::TimeSync(std::span<const ITimeSource* const> sources,
                   ITimeSink& sink)
    : sources_(sources), sink_(sink)
{
}

// uses-cert: stamp GOLD ED39-F6A4-2D2F-5801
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
