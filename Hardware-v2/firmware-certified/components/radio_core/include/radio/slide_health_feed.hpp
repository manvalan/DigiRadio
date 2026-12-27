// uses-cert: stamp-file GOLD F8B9-9E57-0BE2-65A3
/// @file
/// The radio task copies the health of the slideshow into its box.
#pragma once

#include "radio/slide_collector.hpp"
#include "radio/slide_health.hpp"
#include "radio/slide_health_box.hpp"

namespace radio {

/// Publishes the counters of the collector, with where the pictures are
/// kept, into the box the other tasks read. Only for the radio task, which
/// owns the counters.
// uses-cert: stamp GOLD 72A3-A851-A5A7-789C
class SlideHealthFeed final {
public:
    /// The counters and the box must outlive the feed.
    SlideHealthFeed(const SlideCounters& counters, SlideMemoryState memory,
                    SlideHealthBox& box) noexcept;

    /// Replaces the published copy with the counters of this instant.
    void publish();

private:
    const SlideCounters& counters_;
    SlideMemoryState memory_;
    SlideHealthBox& box_;
};

}  // namespace radio
